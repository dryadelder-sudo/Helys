"""The Android launcher brand must not be overridden by translated resources."""
from pathlib import Path
import unittest
import xml.etree.ElementTree as ET

ROOT = Path(__file__).resolve().parents[2] / "android-project/app/src"

class AndroidBrandTest(unittest.TestCase):
    def test_release_brand(self):
        main = ROOT / "main/res"
        default = main / "values/strings.xml"
        for path in main.glob("values*/*.xml"):
            for resource in ET.parse(path).getroot().findall("string"):
                if resource.get("name") == "app_name":
                    self.assertEqual(path, default, str(path))
                    self.assertEqual(resource.text, "Helys")
        self.assertEqual(ET.parse(default).getroot().find("string[@name='app_name']").text, "Helys")

    def test_debug_brand(self):
        path = ROOT / "debug/res/values/strings.xml"
        self.assertEqual(ET.parse(path).getroot().find("string[@name='app_name']").text, "Helys (Dev)")
