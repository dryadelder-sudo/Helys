"""Regression for direct character creation and saved-game navigation.

Compile the exact production callbacks with minimal UI/save stubs. In particular,
a singleton Marine class list must not be used as a Load/New Game menu.
"""
import os
from pathlib import Path
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[2]


def function_body(source, signature):
    start = source.index(signature + "\n{")
    brace = source.index("{", start)
    depth = 1
    end = brace + 1
    while depth:
        depth += (source[end] == "{") - (source[end] == "}")
        end += 1
    return source[start:end]


class HeroCreationNavigationTest(unittest.TestCase):
    def test_create_and_load_paths_do_not_index_stale_class_list(self):
        source = (ROOT / "Source/DiabloUI/hero/selhero.cpp").read_text()
        # The existing unsaved-character path must also bypass the old row index.
        self.assertNotIn("SelheroLoadSelect(1);", source)
        callbacks = "\n".join(function_body(source, signature) for signature in (
            "void SelheroNameSelect(size_t /*value*/)",
            "void SelheroLoadSelect(size_t value)",
            "void SelheroStartGame(bool continueExistingGame)",
        ))
        harness = r"""
#include <cassert>
#include <cstddef>
#include <cstring>
#include <memory>
#include <vector>
using std::size_t;
struct Hero { char name[16] = "Marine"; } selhero_heroInfo;
struct Row { int m_value; };
std::vector<std::unique_ptr<Row>> vecSelHeroDlgItems;
int vecSelHeroDialog = 0;
const char *title = "";
bool selhero_isMultiPlayer = false;
bool selhero_endMenu = false;
bool selhero_isSavegame = false;
enum Result { SELHERO_CONTINUE, SELHERO_NEW_DUNGEON };
Result selhero_result = SELHERO_CONTINUE;
size_t selectedClassRow = 0;
int difficultyShown = 0, cleared = 0, saveCalls = 0, failed = 0;
bool saveSuccess = true;
struct Translation { const char *s; const char *data() const { return s; } };
Translation _(const char *s) { return {s}; }
bool UiValidPlayerName(const char *) { return true; }
void RemoveSelHeroBackground() {}
void AddSelHeroBackground() {}
void UiSelOkDialog(const char *, const char *, bool) {}
void UiErrorOkDialog(Translation, int) { ++failed; }
bool gfnHeroCreate(Hero *) { ++saveCalls; return saveSuccess; }
void SelheroClassSelectorSelect(size_t) {}
void UiInitList_clear() { ++cleared; }
void SelheroFree() { vecSelHeroDlgItems.clear(); }
void LoadBackgroundArt(const char *) {}
void selgame_GameSelection_Select(int) { ++difficultyShown; }
void SelheroStartGame(bool);
"""
        harness += "\n" + callbacks + r"""
int main() {
    // Marine: one class row (ID 6), NOT a Load/New Game list.
    vecSelHeroDlgItems.emplace_back(std::make_unique<Row>(Row{6}));
    SelheroNameSelect(0);
    assert(saveCalls == 1 && difficultyShown == 1);
    assert(selhero_result == SELHERO_NEW_DUNGEON && !selhero_endMenu);
    // No row at all is safe for the direct new-game transition.
    SelheroStartGame(false);
    assert(difficultyShown == 2);
    // Explicit saved-game choices and bounds check.
    vecSelHeroDlgItems.emplace_back(std::make_unique<Row>(Row{0}));
    vecSelHeroDlgItems.emplace_back(std::make_unique<Row>(Row{1}));
    const int before = cleared;
    SelheroLoadSelect(2);
    assert(cleared == before);
    SelheroLoadSelect(0);
    assert(selhero_result == SELHERO_CONTINUE && selhero_endMenu);
    SelheroLoadSelect(1);
    assert(selhero_result == SELHERO_NEW_DUNGEON && difficultyShown == 3);
    // A failed save must not enter the game.
    saveSuccess = false;
    SelheroNameSelect(0);
    assert(failed == 1 && difficultyShown == 3);
    // Multiplayer still enters its new-game path without difficulty dialog.
    saveSuccess = true;
    selhero_isMultiPlayer = true;
    SelheroNameSelect(0);
    assert(selhero_result == SELHERO_NEW_DUNGEON && selhero_endMenu);
    assert(difficultyShown == 3);
}
"""
        with tempfile.TemporaryDirectory() as temp:
            cpp = Path(temp) / "hero_navigation.cpp"
            exe = Path(temp) / "hero_navigation"
            cpp.write_text(harness)
            subprocess.run([os.environ.get("CXX", "c++"), "-std=c++17",
                            "-Wall", "-Wextra", "-Werror", "-fsanitize=undefined",
                            "-fno-sanitize-recover=all", str(cpp), "-o", str(exe)], check=True)
            subprocess.run([str(exe)], check=True)


if __name__ == "__main__":
    unittest.main()
