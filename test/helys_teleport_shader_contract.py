"""Static CPU / Vulkan fragment ordered-dither contract (not a GPU render)."""
import re
from pathlib import Path
root = Path(__file__).resolve().parents[1]
cpu = (root / "Source/fp/fp_teleport_vision.hpp").read_text()
gpu = (root / "Source/vulkan/shaders/teleport_vision.glsl").read_text()
a = [int(x) for x in re.findall(r"\d+", cpu.split("TeleportWallBayer[4][4] = {")[1].split("};")[0])]
b = [int(x) for x in re.findall(r"\d+", gpu.split("int[16](")[1].split(");")[0])]
assert a == b == [0,8,2,10,12,4,14,6,3,11,1,9,15,7,13,5]
assert "TeleportWallSamples = 2" in cpu and "TELEPORT_WALL_SAMPLES = 2" in gpu
assert sum(v < 2 for v in a) == 2 and "discard;" in gpu
print("Teleport Vision CPU/GLSL static mask PASS (2/16)")
