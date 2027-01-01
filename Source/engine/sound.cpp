/**
 * @file sound.cpp
 *
 * Implementation of functions setting up the audio pipeline.
 */
#include "engine/sound.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <list>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <utility>

#ifdef USE_SDL3
#include <SDL3/SDL_error.h>
#include <SDL3/SDL_timer.h>
#include <SDL3_mixer/SDL_mixer.h>
#else
#include <Aulib/Stream.h>
#include <SDL.h>
#endif

#include "appfat.h"
#include "engine/assets.hpp"
#include "game_mode.hpp"
#include "options.h"
#include "utils/log.hpp"
#include "utils/math.h"
#include "utils/sdl_mutex.h"
#include "utils/status_macros.hpp"
#include "utils/stdcompat/shared_ptr_array.hpp"
#include "utils/str_cat.hpp"
#include "utils/stubs.h"

namespace devilution {

bool gbSndInited;

#ifdef USE_SDL3
MIX_Mixer *CurrentMixer;
#endif

/** The active background music track id. */
_music_id sgnMusicTrack = NUM_MUSIC;

bool gbMusicOn = true;
/** Specifies whether sound effects are enabled. */
bool gbSoundOn = true;

namespace {

SoundSample music;
struct HelysSoundSlot {
    std::unique_ptr<TSnd> sound;
    bool tried = false;
};
// A bounded per-hand voice pool: no shared 80 ms legacy SFX throttle.
constexpr unsigned HelysVoiceCount = 12;
struct HelysCombatSlot {
    HelysSoundSlot sample;
    std::array<SoundSample, HelysVoiceCount - 1> voices;
    unsigned next = 0;
};
struct HelysHandAudio {
    std::array<std::array<HelysCombatSlot, 3>, 5> combat;
    std::array<std::array<HelysSoundSlot, 3>, 5> motor;
    unsigned activeMotor = 5, lastSpin = 0;
    int lastVolume = VOLUME_MIN;
};
std::array<HelysHandAudio, 2> HelysHands;
constexpr int HelysHandPan(unsigned hand) { return hand == 0 ? -1400 : 1400; }

TSnd *LoadHelysSound(HelysSoundSlot &slot, unsigned tier, unsigned event, bool motor)
{
    if (!slot.tried) {
        slot.tried = true;
        const auto path = StrCat("two_fronts\\audio\\", tier, motor ? "_motor" : "_", event, ".wav");
        auto loaded = SoundFileLoadWithStatus(path.c_str());
        if (loaded && *loaded && (*loaded)->DSB.IsLoaded()) slot.sound = std::move(*loaded);
    }
    return slot.sound.get();
}
void StopHelysMotor(HelysHandAudio &hand)
{
    if (hand.activeMotor < 5) for (auto &slot : hand.motor[hand.activeMotor])
        if (slot.sound && slot.sound->DSB.IsLoaded()) slot.sound->DSB.Stop();
    hand.activeMotor = 5;
    hand.lastSpin = 0;
}
void ClearHelysAudio()
{
    for (auto &hand : HelysHands) {
        StopHelysMotor(hand);
        for (auto &tier : hand.combat) for (auto &slot : tier) {
            for (auto &voice : slot.voices) if (voice.IsLoaded()) { voice.Stop(); voice.Release(); }
            slot.sample = {};
            slot.next = 0;
        }
        for (auto &tier : hand.motor) for (auto &slot : tier) slot = {};
    }
}

std::string GetMp3Path(const char *path)
{
	std::string mp3Path = path;
	const std::string::size_type dot = mp3Path.find_last_of('.');
	mp3Path.replace(dot + 1, mp3Path.size() - (dot + 1), "mp3");
	return mp3Path;
}

std::expected<void, std::string> LoadAudioFile(const char *path, bool stream, SoundSample &result)
{
	bool isMp3 = true;
	std::string foundPath = GetMp3Path(path);
	AssetRef ref = FindAsset(foundPath.c_str());
	if (!ref.ok()) {
		ref = FindAsset(path);
		foundPath = path;
		isMp3 = false;
	}
	if (!ref.ok()) {
		return std::unexpected(StrCat("Audio file not found\n", path, "\n", SDL_GetError(), "\n" __FILE__ ":", __LINE__));
	}

#ifdef STREAM_ALL_AUDIO_MIN_FILE_SIZE
#if STREAM_ALL_AUDIO_MIN_FILE_SIZE == 0
	stream = true;
#else
	size_t size;
	if (!stream) {
		size = ref.size();
		stream = size >= STREAM_ALL_AUDIO_MIN_FILE_SIZE;
	}
#endif
#endif

	if (stream) {
		if (result.SetChunkStream(foundPath, isMp3, /*logErrors=*/true) != 0) {
			return std::unexpected(StrCat("Failed to load audio file\n", foundPath, "\n", SDL_GetError(), "\n" __FILE__ ":", __LINE__));
		}
	} else {
#if !defined(STREAM_ALL_AUDIO_MIN_FILE_SIZE) || STREAM_ALL_AUDIO_MIN_FILE_SIZE == 0
		const size_t size = ref.size();
#endif
		AssetHandle handle = OpenAsset(std::move(ref));
		if (!handle.ok()) {
			return std::unexpected(StrCat("Failed to load audio file\n", foundPath, "\n", SDL_GetError(), "\n" __FILE__ ":", __LINE__));
		}
		auto waveFile = MakeArraySharedPtr<std::uint8_t>(size);
		if (!handle.read(waveFile.get(), size)) {
			return std::unexpected(StrCat("Failed to read file\n", foundPath, ": ", SDL_GetError(), __FILE__ ":", __LINE__));
		}
		const int error = result.SetChunk(waveFile, size, isMp3);
		if (error != 0) {
			return std::unexpected(SDL_GetError());
		}
	}
	return {};
}

std::list<std::unique_ptr<SoundSample>> duplicateSounds;
std::optional<SdlMutex> duplicateSoundsMutex;

SoundSample *DuplicateSound(const SoundSample &sound)
{
	auto duplicate = std::make_unique<SoundSample>();
	if (duplicate->DuplicateFrom(sound) != 0)
		return nullptr;
	auto *result = duplicate.get();
	decltype(duplicateSounds.begin()) it;
	{
		const std::lock_guard<SdlMutex> lock(*duplicateSoundsMutex);
		duplicateSounds.push_back(std::move(duplicate));
		it = duplicateSounds.end();
		--it;
	}
#ifndef USE_SDL3
	result->SetFinishCallback([it]([[maybe_unused]] Aulib::Stream &stream) {
		const std::lock_guard<SdlMutex> lock(*duplicateSoundsMutex);
		duplicateSounds.erase(it);
	});
#endif
	return result;
}

/** Maps from track ID to track name in spawn. */
const char *const SpawnMusicTracks[NUM_MUSIC] = {
	"music\\stowne.wav",
	"music\\slvla.wav",
	"music\\slvla.wav",
	"music\\slvla.wav",
	"music\\slvla.wav",
	"music\\dlvlf.wav",
	"music\\dlvle.wav",
	"music\\sintro.wav",
};
/** Maps from track ID to track name. */
const char *const MusicTracks[NUM_MUSIC] = {
	"music\\dtowne.wav",
	"music\\dlvla.wav",
	"music\\dlvlb.wav",
	"music\\dlvlc.wav",
	"music\\dlvld.wav",
	"music\\dlvlf.wav",
	"music\\dlvle.wav",
	"music\\dintro.wav",
};

int CapVolume(int volume)
{
	return std::clamp(volume, VOLUME_MIN, VOLUME_MAX);
}

void OptionAudioChanged()
{
	effects_cleanup_sfx(false);
	music_stop();
	snd_deinit();
	snd_init();
	music_start(TMUSIC_INTRO);
	if (gbRunGame)
		sound_init();
	else
		ui_sound_init();
}

const auto OptionChangeSampleRate = (GetOptions().Audio.sampleRate.SetValueChangedCallback(OptionAudioChanged), true);
const auto OptionChangeChannels = (GetOptions().Audio.channels.SetValueChangedCallback(OptionAudioChanged), true);
const auto OptionChangeBufferSize = (GetOptions().Audio.bufferSize.SetValueChangedCallback(OptionAudioChanged), true);
const auto OptionChangeResamplingQuality = (GetOptions().Audio.resamplingQuality.SetValueChangedCallback(OptionAudioChanged), true);
const auto OptionChangeResampler = (GetOptions().Audio.resampler.SetValueChangedCallback(OptionAudioChanged), true);
const auto OptionChangeDevice = (GetOptions().Audio.device.SetValueChangedCallback(OptionAudioChanged), true);

} // namespace

void PlayHelysCombatAudio(unsigned hand, unsigned tier, unsigned event, int volume, int pan)
{
    if (!gbSndInited || !gbSoundOn || hand >= HelysHands.size() || tier >= 5 || event >= 3) return;
    auto &slot = HelysHands[hand].combat[tier][event];
    auto *sample = LoadHelysSound(slot.sample, tier, event, false);
    if (!sample) return;
    // Keep an independent voice per overlapping shot. Reuse idle voices first,
    // and only steal from this same weapon/event pool if its bounded capacity is full.
    auto voiceAt = [&](unsigned i) -> SoundSample & { return i == 0 ? sample->DSB : slot.voices[i - 1]; };
    unsigned chosen = slot.next;
    for (unsigned i = 0; i < HelysVoiceCount; ++i) {
        const unsigned candidate = (slot.next + i) % HelysVoiceCount;
        if (!voiceAt(candidate).IsPlaying()) { chosen = candidate; break; }
    }
    auto &voice = voiceAt(chosen);
    if (!voice.IsLoaded() && voice.DuplicateFrom(sample->DSB) != 0) return;
    if (voice.IsPlaying()) voice.Stop();
    slot.next = (chosen + 1) % HelysVoiceCount;
    if (event == 0) pan = HelysHandPan(hand); // impacts retain world panning
    voice.PlayWithVolumeAndPan(std::max(ATTENUATION_MIN, volume - 1250), *GetOptions().Audio.soundVolume, pan);
}
void UpdateHelysMotorAudio(unsigned hand, unsigned tier, unsigned spinMs)
{
    if (hand >= HelysHands.size()) return;
    auto &state = HelysHands[hand];
    if (!gbSndInited || !gbSoundOn || tier >= 5 || spinMs == 0) { StopHelysMotor(state); return; }
    spinMs = std::min(500U, spinMs);
    const int userVolume = *GetOptions().Audio.soundVolume;
    if (state.activeMotor == tier && state.lastSpin == spinMs && state.lastVolume == userVolume) return;
    if (state.activeMotor != tier) {
        StopHelysMotor(state);
        state.activeMotor = tier;
        for (unsigned j = 0; j < 3; ++j) if (auto *s = LoadHelysSound(state.motor[tier][j], tier, j, true)) {
            s->DSB.SetVolume(ATTENUATION_MIN, ATTENUATION_MIN, 0);
            s->DSB.SetStereoPosition(HelysHandPan(hand));
            s->DSB.Play(0);
        }
    }
    const double speed = double(spinMs) / 500;
    const double band = std::clamp((speed - .15) / .85 * 2., 0., 2.);
    for (unsigned j = 0; j < 3; ++j) if (auto *s = state.motor[tier][j].sound.get()) {
        const double gain = std::max(0., 1. - std::abs(band - j)) * speed;
        const int attenuation = gain <= .001 ? ATTENUATION_MIN : std::max(ATTENUATION_MIN, int(2126 * std::log10(gain)) - 1700 + userVolume * 4);
        s->DSB.SetVolume(attenuation, ATTENUATION_MIN, 0);
    }
    state.lastSpin = spinMs;
    state.lastVolume = userVolume;
}

#ifdef _DEBUG
bool HelysCheckAudioMix()
{
    if (!gbSndInited || !gbSoundOn) return false;
    auto activeCombat = [](unsigned hand, unsigned tier) {
        auto &slot = HelysHands[hand].combat[tier][0];
        unsigned count = slot.sample.sound && slot.sample.sound->DSB.IsPlaying() ? 1 : 0;
        for (auto &voice : slot.voices) count += voice.IsPlaying() ? 1 : 0;
        return count;
    };
    auto activeMotor = [](unsigned hand, unsigned tier) {
        unsigned count = 0;
        for (auto &slot : HelysHands[hand].motor[tier])
            count += slot.sound && slot.sound->DSB.IsPlaying() ? 1 : 0;
        return count;
    };
    // Same tier simultaneous (the old shared throttle suppressed one shot).
    PlayHelysCombatAudio(0, 1, 0, 0, 0);
    PlayHelysCombatAudio(1, 1, 0, 0, 0);
    PlayHelysCombatAudio(0, 1, 0, 0, 0);
    const bool simultaneous = activeCombat(0, 1) >= 2 && activeCombat(1, 1) >= 1;
    // Two distinct motor tiers, independent speeds, then stop only the left.
    UpdateHelysMotorAudio(0, 1, 500);
    UpdateHelysMotorAudio(1, 4, 250);
    const bool twoMotors = activeMotor(0, 1) == 3 && activeMotor(1, 4) == 3;
    PlayHelysCombatAudio(0, 2, 0, 0, 0);
    PlayHelysCombatAudio(1, 4, 0, 0, 0);
    const bool different = activeCombat(0, 2) >= 1 && activeCombat(1, 4) >= 1;
    UpdateHelysMotorAudio(0, 5, 0);
    const bool independent = activeMotor(0, 1) == 0 && activeMotor(1, 4) == 3;
    UpdateHelysMotorAudio(1, 5, 0);
    LogInfo("Helys audio QA simultaneous={} different={} twoMotors={} independentStop={}", simultaneous, different, twoMotors, independent);
    return simultaneous && different && twoMotors && independent;
}
#endif

void ClearDuplicateSounds()
{
    ClearHelysAudio();
	// Move sound samples to a temporary list,
	// avoiding a deadlock that involves SDL's
	// mixer lock being taken by finalizers
	std::list<std::unique_ptr<SoundSample>> drain;
	{
		const std::lock_guard<SdlMutex> lock(*duplicateSoundsMutex);
		drain = std::move(duplicateSounds);
		duplicateSounds.clear();
	}
}

void snd_play_snd(TSnd *pSnd, int lVolume, int lPan, int userVolume)
{
	if (pSnd == nullptr || !gbSoundOn) {
		return;
	}

	const uint32_t tc = SDL_GetTicks();
	if (tc - pSnd->start_tc < 80) {
		return;
	}

	SoundSample *sound = &pSnd->DSB;
	if (sound->IsPlaying()) {
		sound = DuplicateSound(*sound);
		if (sound == nullptr)
			return;
	}

	sound->PlayWithVolumeAndPan(lVolume, userVolume, lPan);
	pSnd->start_tc = tc;
}

std::expected<std::unique_ptr<TSnd>, std::string> SoundFileLoadWithStatus(const char *path, bool stream)
{
	auto snd = std::make_unique<TSnd>();
	snd->start_tc = SDL_GetTicks() - 80 - 1;
#ifndef NOSOUND
	RETURN_IF_ERROR(LoadAudioFile(path, stream, snd->DSB));
#endif
	return snd;
}

std::unique_ptr<TSnd> sound_file_load(const char *path, bool stream)
{
	std::expected<std::unique_ptr<TSnd>, std::string> result = SoundFileLoadWithStatus(path, stream);
	if (!result.has_value()) app_fatal(result.error());
	return std::move(result).value();
}

TSnd::~TSnd()
{
	if (DSB.IsLoaded())
		DSB.Stop();
	DSB.Release();
}

void snd_init()
{
	GetOptions().Audio.soundVolume.SetValue(CapVolume(*GetOptions().Audio.soundVolume));
	gbSoundOn = *GetOptions().Audio.soundVolume > VOLUME_MIN;
	sgbSaveSoundOn = gbSoundOn;

	GetOptions().Audio.musicVolume.SetValue(CapVolume(*GetOptions().Audio.musicVolume));
	gbMusicOn = *GetOptions().Audio.musicVolume > VOLUME_MIN;

	// Initialize the SDL_audiolib library. Set the output sample rate to
	// 22kHz, the audio format to 16-bit signed, use 2 output channels
	// (stereo), and a 2KiB output buffer.
#ifdef USE_SDL3
	if (!MIX_Init()) {
		LogError(LogCategory::Audio, "Failed to initialize SDL_mixer: {}", SDL_GetError());
		return;
	}
	const AudioOptions &audioOptions = GetOptions().Audio;
	SDL_AudioSpec specHint = {};
	specHint.format = SDL_AUDIO_S16LE;
	specHint.channels = *audioOptions.channels;
	specHint.freq = static_cast<int>(*audioOptions.sampleRate);
	CurrentMixer = MIX_CreateMixerDevice(audioOptions.device.id(), &specHint);
	if (CurrentMixer == nullptr) {
		LogError(LogCategory::Audio, "Failed to create mixer device: {}", SDL_GetError());
		SDL_ClearError();
		MIX_Quit();
		return;
	}
#else
	if (!Aulib::init(*GetOptions().Audio.sampleRate, AUDIO_S16, *GetOptions().Audio.channels, *GetOptions().Audio.bufferSize, *GetOptions().Audio.device)) {
		LogError(LogCategory::Audio, "Failed to initialize audio (Aulib::init): {}", SDL_GetError());
		return;
	}
	LogVerbose(LogCategory::Audio, "Aulib sampleRate={} channels={} frameSize={} format={:#x}",
	    Aulib::sampleRate(), Aulib::channelCount(), Aulib::frameSize(), Aulib::sampleFormat());
#endif

	duplicateSoundsMutex.emplace();
	gbSndInited = true;
}

void snd_deinit()
{
	if (gbSndInited) {
		ClearDuplicateSounds();
#ifdef USE_SDL3
		MIX_DestroyMixer(CurrentMixer);
		CurrentMixer = nullptr;
		MIX_Quit();
#else
		Aulib::quit();
#endif
		duplicateSoundsMutex = std::nullopt;
	}

	gbSndInited = false;
}

_music_id GetLevelMusic(dungeon_type dungeonType)
{
	switch (dungeonType) {
	case DTYPE_TOWN:
		return TMUSIC_TOWN;
	case DTYPE_CATHEDRAL:
		return TMUSIC_CATHEDRAL;
	case DTYPE_CATACOMBS:
		return TMUSIC_CATACOMBS;
	case DTYPE_CAVES:
		return TMUSIC_CAVES;
	case DTYPE_HELL:
		return TMUSIC_HELL;
	case DTYPE_NEST:
		return TMUSIC_NEST;
	case DTYPE_CRYPT:
		return TMUSIC_CRYPT;
	default:
		return TMUSIC_INTRO;
	}
}

void music_stop()
{
	music.Release();
	sgnMusicTrack = NUM_MUSIC;
}

void music_start(_music_id nTrack)
{
	const char *trackPath;

	assert(nTrack < NUM_MUSIC);
	music_stop();
	if (!gbMusicOn)
		return;
	if (HaveFullMusic())
		trackPath = MusicTracks[nTrack];
	else
		trackPath = SpawnMusicTracks[nTrack];

#ifdef DISABLE_STREAMING_MUSIC
	const bool stream = false;
#else
	const bool stream = true;
#endif
	if (!LoadAudioFile(trackPath, stream, music).has_value()) {
		music_stop();
		return;
	}

	music.SetVolume(*GetOptions().Audio.musicVolume, VOLUME_MIN, VOLUME_MAX);
	if (!music.Play(/*numIterations=*/0)) {
		LogError(LogCategory::Audio, "Aulib::Stream::play (from music_start): {}", SDL_GetError());
		music_stop();
		return;
	}

	sgnMusicTrack = nTrack;
}

void sound_disable_music(bool disable)
{
	if (disable) {
		music_stop();
	} else if (sgnMusicTrack != NUM_MUSIC) {
		music_start(sgnMusicTrack);
	}
}

int sound_get_or_set_music_volume(int volume)
{
	if (volume == 1)
		return *GetOptions().Audio.musicVolume;

	GetOptions().Audio.musicVolume.SetValue(volume);

	if (music.IsLoaded())
		music.SetVolume(*GetOptions().Audio.musicVolume, VOLUME_MIN, VOLUME_MAX);

	return *GetOptions().Audio.musicVolume;
}

int sound_get_or_set_sound_volume(int volume)
{
	if (volume == 1)
		return *GetOptions().Audio.soundVolume;

	GetOptions().Audio.soundVolume.SetValue(volume);

	return *GetOptions().Audio.soundVolume;
}

int SoundGetOrSetAudioCuesVolume(int volume)
{
	if (volume == 1)
		return *GetOptions().Audio.audioCuesVolume;

	GetOptions().Audio.audioCuesVolume.SetValue(volume);

	return *GetOptions().Audio.audioCuesVolume;
}

void music_mute()
{
	if (music.IsLoaded())
		music.Mute();
}

void music_unmute()
{
	if (music.IsLoaded())
		music.Unmute();
}

} // namespace devilution
