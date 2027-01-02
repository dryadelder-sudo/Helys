#pragma once

#include <cstdint>
#include <array>
#include <algorithm>
#include <cmath>
#include <string_view>

namespace devilution::two_fronts {

// Design staging: no native item IDs, drop roll, or combat hooks are assigned here.
enum class HorizonVariant : uint8_t { Ordinary, Guardian, Event };
enum class HorizonVisualState : uint8_t { Standby, Block };

// Reuse the exact same mesh and stippled field art for every tier.
enum class HorizonTint : uint8_t { Cyan, White, Pink, Blue, Green, Red, Gold, Count };
using HorizonRGB = std::array<int,3>;
constexpr HorizonTint HorizonTierTint(HorizonVariant variant, unsigned tier)
{
    if (tier < 1 || tier > 3 || variant == HorizonVariant::Guardian) return HorizonTint::Cyan;
    if (variant == HorizonVariant::Event)
        return std::array{HorizonTint::Green,HorizonTint::Red,HorizonTint::Gold}[tier-1];
    return std::array{HorizonTint::White,HorizonTint::Pink,HorizonTint::Blue}[tier-1];
}
constexpr HorizonRGB HorizonTintRGB(HorizonTint tint)
{
    switch(tint) {
    case HorizonTint::White: return {255,255,255};
    case HorizonTint::Pink: return {255,75,178};
    case HorizonTint::Blue: return {35,100,255};
    case HorizonTint::Green: return {35,255,45};
    case HorizonTint::Red: return {255,25,30};
    case HorizonTint::Gold: return {255,191,0};
    default: return {30,203,230};
    }
}
constexpr bool HorizonIsEnergy(HorizonRGB source)
{
    return source[1] > source[0]+16 && source[2] > source[0]+16;
}
constexpr HorizonRGB HorizonTintEnergy(HorizonRGB source, HorizonTint tint)
{
    if (tint == HorizonTint::Cyan || !HorizonIsEnergy(source)) return source;
    const auto target=HorizonTintRGB(tint);
    const int energy=std::max(source[1],source[2]);
    const int neutral=source[0];
    for (unsigned c=0;c<3;++c)
        source[c]=neutral+(energy-neutral)*target[c]/255;
    return source;
}


inline constexpr std::string_view HorizonBaseName = "Horizon";
inline constexpr std::string_view HorizonInventoryArt = "two_fronts/event_horizon/inventory.clx";
inline constexpr std::string_view HorizonFieldArt = "two_fronts/event_horizon/field.clx";
inline constexpr std::string_view HorizonDirectionalArt = "two_fronts/event_horizon/field_directions.clx";
inline constexpr std::string_view HorizonRgbaFieldArt = "two_fronts/event_horizon/field.png";
inline constexpr std::string_view HorizonPalette = "two_fronts/event_horizon/palette.rgb";

struct HorizonUniqueProfile {
    std::string_view name;
    int armorPercent, flatArmor, blockBonusPercent, allAttributes, allResistPercent, flatAbsorption;
    int energyConversionPercent;
    bool indestructible, fastestHitRecovery, fastestBlock, omnidirectionalBlock, absoluteBlock;
};

constexpr HorizonUniqueProfile HorizonProfile(HorizonVariant variant)
{
    switch (variant) {
    case HorizonVariant::Guardian:
        return { "Helys Guardian Horizon", 100, 30, 25, 100, 50, 30, 25, true, true, true, true, false };
    case HorizonVariant::Event:
        return { "Helys Event Horizon", 500, 200, 100, 100, 100, 200, 100, true, true, true, true, true };
    default:
        return { HorizonBaseName, 0, 0, 0, 0, 0, 0, 0, false, false, false, false, false };
    }
}

// One asset identity regardless of tier, affix, rarity or camera. Rendering
// selects the field frame from the authoritative native block animation.
constexpr unsigned HorizonFieldFrame(HorizonVisualState state)
{
    return state == HorizonVisualState::Block ? 1U : 0U;
}

// Eight native directions, with standby/block stored consecutively.
constexpr unsigned HorizonDirectionalFrame(HorizonVisualState state, unsigned direction)
{
    return (direction % 8U) * 2U + HorizonFieldFrame(state);
}

// Offsets are measured from the actual actor sprite's feet in native screen
// pixels. A compact shield follows the forearm, while expanded field protects
// the whole body. The shield is on the character's left in the normal slot.
// A compact field extends with the native block animation, holds briefly,
// then retracts. No physics or combat timing is changed.
inline constexpr unsigned HorizonPoseCount = 9;
constexpr double HorizonBlockPose(bool blocking, double progress)
{
    if (!blocking || !(progress >= 0.0 && progress <= 1.0)) return 0.0;
    const double t = progress < 0.30 ? progress / 0.30 : progress > 0.65 ? (1.0 - progress) / 0.35 : 1.0;
    return t * t * (3.0 - 2.0 * t);
}
constexpr unsigned HorizonPoseFrame(double pose)
{
    return !(pose > 0.0) ? 0U : pose >= 1.0 ? HorizonPoseCount - 1 : unsigned(pose * (HorizonPoseCount - 1) + 0.5);
}

// Shared equipment attachment coordinates in actor-local tile units.
// Left is always the actor's left, independent of camera direction or tier.
struct HorizonAttachment { double forward,left,elevation; };
constexpr HorizonAttachment HorizonAttach(double pose)
{
    if(!(pose>0.))pose=0.;
    if(pose>1.)pose=1.;
    return {.08+.30*pose,.26-.16*pose,.55*(1.-pose)};
}
inline constexpr unsigned HorizonFullWidth=96,HorizonFullHeight=144;
constexpr unsigned HorizonFrameWidth(unsigned frame) {return 28+(HorizonFullWidth-28)*(frame>=HorizonPoseCount?HorizonPoseCount-1:frame)/(HorizonPoseCount-1);}
constexpr unsigned HorizonFrameHeight(unsigned frame) {return 42+(HorizonFullHeight-42)*(frame>=HorizonPoseCount?HorizonPoseCount-1:frame)/(HorizonPoseCount-1);}
constexpr double HorizonViewScale(double width,double height) {
    return width/HorizonFullWidth<height/HorizonFullHeight?width/HorizonFullWidth:height/HorizonFullHeight;
}
// Original articulated Helys guard gauntlet. Body art is not altered:
// the mechanical sleeve replaces the block presentation as a separate layer.
// Dimensions are actor-local tile units; wrist is the actual field center.
struct HorizonGuardPoint {
    double forward,left,z;
    constexpr HorizonGuardPoint operator+(HorizonGuardPoint b) const {return {forward+b.forward,left+b.left,z+b.z};}
    constexpr HorizonGuardPoint operator-(HorizonGuardPoint b) const {return {forward-b.forward,left-b.left,z-b.z};}
    constexpr HorizonGuardPoint operator*(double n) const {return {forward*n,left*n,z*n};}
};
constexpr double HorizonGuardPhase(double pose) {
    return double(HorizonPoseFrame(pose))/(HorizonPoseCount-1);
}
struct HorizonGuardJoints {HorizonGuardPoint shoulder,elbow,wrist;double radius;};
inline HorizonGuardJoints HorizonGuardRig(double pose,double bodyHeight,double fieldHeight)
{
    pose=HorizonGuardPhase(pose);
    bodyHeight=std::clamp(bodyHeight,.75,3.);
    const auto anchor=HorizonAttach(pose);
    const double r=std::clamp(bodyHeight*.065,.055,.14);
    return {{-.035,.22,bodyHeight*.72},
        {-.10+.26*pose,.34-.13*pose,bodyHeight*(.54+.10*pose)},
        {anchor.forward,anchor.left,anchor.elevation+fieldHeight*.5},r};
}
// FPS has no visible actor shoulder: anchor the sleeve to the lower edge of
// the camera, not the actor-local shoulder above the field. Construct the
// same mesh from camera-local joints with a fixed screen-space shoulder and
// elbow below the moving field. The caller mirrors the entire rig by hand.
inline constexpr double HorizonViewGuardDepth = .92;
inline HorizonGuardJoints HorizonViewGuardRig(double phase, int width, int height,
    double wristX, double wristY)
{
    phase=HorizonGuardPhase(phase);
    const double scale=std::max(1.,height*.52);
    const auto joint=[&](double x,double y,double depth) {
        return HorizonGuardPoint{depth-HorizonViewGuardDepth,
            (wristX-x)*depth/scale,(wristY-y)*depth/scale};
    };
    return {joint(width*.10,height*1.15,.74),
        joint(width*(.13+.13*phase),height*.96,.80),
        {0.,0.,0.},.095};
}
struct HorizonGuardFace {std::array<HorizonGuardPoint,3> points;unsigned material;};
// Native global palette ramps (gray, blue, gold); no source art needed.
constexpr uint8_t HorizonGuardColor(unsigned face,bool gold) {
    return face==4?(gold?194:178):face==0?252:face==1?248:face==2?244:241;
}
inline HorizonGuardPoint HorizonGuardCross(HorizonGuardPoint a,HorizonGuardPoint b) {
    return {a.left*b.z-a.z*b.left,a.z*b.forward-a.forward*b.z,a.forward*b.left-a.left*b.forward};
}
inline HorizonGuardPoint HorizonGuardUnit(HorizonGuardPoint a) {
    const double n=std::sqrt(a.forward*a.forward+a.left*a.left+a.z*a.z);
    return n>1e-8?a*(1./n):HorizonGuardPoint{1,0,0};
}
// Six-sided alloy segments, knuckle and emitter cuff. Explicit caps and
// alternating facets create an original readable mechanical silhouette.
template<class Submit>
inline void EmitHorizonGuard(const HorizonGuardJoints& rig,Submit&& submit)
{
    const auto segment=[&](HorizonGuardPoint a,HorizonGuardPoint b,double ra,double rb,unsigned accent) {
        const auto axis=HorizonGuardUnit(b-a);
        const auto u=HorizonGuardUnit(HorizonGuardCross(axis,std::abs(axis.z)<.9?HorizonGuardPoint{0,0,1}:HorizonGuardPoint{0,1,0}));
        const auto v=HorizonGuardCross(axis,u);
        std::array<HorizonGuardPoint,6> from{},to{};
        for(unsigned i=0;i<6;++i) {
            const double angle=double(i)*3.14159265358979323846/3.;
            const auto normal=u*std::cos(angle)+v*std::sin(angle);
            from[i]=a+normal*ra;to[i]=b+normal*rb;
        }
        for(unsigned i=0;i<6;++i) {
            const auto n=(i+1)%6;const unsigned m=accent?accent:1+i%3;
            submit(HorizonGuardFace{{from[i],to[i],to[n]},m});
            submit(HorizonGuardFace{{from[i],to[n],from[n]},m});
            submit(HorizonGuardFace{{a,from[n],from[i]},0});
            submit(HorizonGuardFace{{b,to[i],to[n]},0});
        }
    };
    const auto upper=rig.elbow-rig.shoulder;
    const auto lower=rig.wrist-rig.elbow;
    segment(rig.shoulder,rig.elbow,rig.radius*1.2,rig.radius*.88,0);
    segment(rig.elbow-upper*.10,rig.elbow+lower*.12,rig.radius,rig.radius,2);
    segment(rig.elbow,rig.wrist,rig.radius*.92,rig.radius*.67,0);
    segment(rig.wrist-lower*.20,rig.wrist+lower*.04,rig.radius*1.08,rig.radius*.96,4);
}


struct HorizonActorPlacement {
    int x, y;
    bool behind;
};

constexpr HorizonActorPlacement HorizonActorAnchor(HorizonVisualState state, unsigned direction, bool oppositeHand = false)
{
    direction %= 8;
    if (state == HorizonVisualState::Block) {
        constexpr int ForwardX[8] = { 0, -6, -9, -6, 0, 6, 9, 6 };
        constexpr int ForwardY[8] = { 2, 1, 0, -2, -3, -2, 0, 1 };
        return { ForwardX[direction], ForwardY[direction], direction >= 3 && direction <= 5 };
    }
    const unsigned side = oppositeHand ? (direction + 4) % 8 : direction;
    // Native shield reference (south-facing idle): screen-left, centered
    // above the feet. R20's real eight-direction comparison showed the
    // compact field was 10–14px too low and too far inside the torso in profile.
    constexpr int ArmX[8] = { -13, -13, -15, -12, 14, 14, 15, 9 };
    constexpr int ArmY[8] = { -25, -24, -23, -26, -28, -27, -25, -25 };
    return { ArmX[side], ArmY[side], side >= 2 && side <= 4 };
}

// Native actor art is roughly a person tall at 80 pixels. Do not draw the
// 144-pixel source field 1:1; its artwork is independent of world scale.
constexpr int HorizonActorRenderHeight(HorizonVisualState state, int sourceHeight)
{
    return state == HorizonVisualState::Block ? (sourceHeight * 5 + 4) / 8 : (sourceHeight * 4 + 2) / 5;
}

// Refine the nominal arm center using the current decoded actor frame.
// The narrow weighted neighborhood prefers the predicted hand over the torso.
// Limit correction to four pixels; an empty region never causes a jump.
struct HorizonPoseDelta {
    int x, y;
};

template <typename Occupied>
constexpr HorizonPoseDelta HorizonPoseCorrection(int centerX, int centerY, Occupied occupied)
{
    constexpr int Radius = 7;
    int total = 0, sumX = 0, sumY = 0;
    for (int dy = -Radius; dy <= Radius; ++dy) {
        for (int dx = -Radius; dx <= Radius; ++dx) {
            if (!occupied(centerX + dx, centerY + dy))
                continue;
            const int weight = (Radius + 1 - (dx < 0 ? -dx : dx)) * (Radius + 1 - (dy < 0 ? -dy : dy));
            total += weight;
            sumX += weight * dx;
            sumY += weight * dy;
        }
    }
    if (total == 0)
        return { 0, 0 };
    const auto clamp = [](int v) { return v < -4 ? -4 : v > 4 ? 4 : v; };
    const auto rounded = [total](int v) { return (v + (v < 0 ? -total / 2 : total / 2)) / total; };
    return { clamp(rounded(sumX)), clamp(rounded(sumY)) };
}

struct HorizonViewPlacement {
    int centerX, bottomY, height;
};

// Camera-local shield anchor: false is screen-left; true is screen-right.
// In an alternate legal slot mirror the entire placement. Blocking brings it
// inward and upward while staying on the same side of the player's view.
constexpr HorizonViewPlacement HorizonViewAnchor(HorizonVisualState state, int viewportWidth, int viewportHeight, bool oppositeHand = false)
{
    const bool blocking = state == HorizonVisualState::Block;
    const int center = viewportWidth * (blocking ? 43 : 20) / 100;
    return {
        oppositeHand ? viewportWidth - center : center,
        viewportHeight * (blocking ? 105 : 82) / 100,
        viewportHeight * (blocking ? 78 : 43) / 100,
    };
}

// Keep cyan energy chromatic when reducing the source's RGB palette to the
// native indexed framebuffer. A neutral white is not a suitable cyan glow.
constexpr int HorizonColorDistance(int r, int g, int b, int pr, int pg, int pb)
{
    const int dr = r - pr, dg = g - pg, db = b - pb;
    const int cyan = (g < b ? g : b) - r;
    const int candidateCyan = (pg < pb ? pg : pb) - pr;
    const int chromaGap = cyan - candidateCyan;
    return dr * dr * 3 + dg * dg * 6 + db * db
        + (cyan >= 16 ? (candidateCyan < 8 ? 32000 : 0) + chromaGap * chromaGap * 2 : 0);
}

// Prefer hue-correct palette entries for colored energy, while retaining
// the source's brightness gradient. All values are bounded 8-bit channels.
constexpr int HorizonFieldColorDistance(HorizonRGB color,HorizonRGB candidate)
{
    int distance=HorizonColorDistance(color[0],color[1],color[2],candidate[0],candidate[1],candidate[2]);
    for (unsigned i=0;i<3;++i) for (unsigned j=i+1;j<3;++j) {
        const int expected=color[i]-color[j], actual=candidate[i]-candidate[j];
        const int delta=expected-actual;
        distance+=2*delta*delta;
        if ((expected>=24 && actual<8) || (expected<=-24 && actual>-8)) distance+=16000;
    }
    return distance;
}

// Pure conversion arithmetic only. Caller must supply actual eligible blocked
// damage once per accepted hit, all quantities in the same fixed-point units.
// This function does not decide eligibility, damage ordering or hit acceptance.
constexpr int HorizonManaCredit(HorizonVariant variant, int blockedDamage, int missingMana)
{
    if (blockedDamage <= 0 || missingMana <= 0)
        return 0;
    const auto credit = static_cast<int64_t>(blockedDamage) * HorizonProfile(variant).energyConversionPercent / 100;
    return credit < missingMana ? static_cast<int>(credit) : missingMana;
}

} // namespace devilution::two_fronts

