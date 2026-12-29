"""Compile and exercise the portable FPS touch gesture state machine."""
from pathlib import Path
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[2]

class TouchLookContract(unittest.TestCase):
    def test_native_gesture(self):
        with tempfile.TemporaryDirectory() as temp:
            exe = Path(temp) / "touch-look-test"
            subprocess.run(["g++", "-std=c++17", "-Wall", "-Wextra", "-Werror",
                            "-pedantic", "-I", str(ROOT / "Source"),
                            str(ROOT / "ci/android/fp_touch_look_test.cpp"),
                            "-o", str(exe)], check=True)
            subprocess.run([str(exe)], check=True)
