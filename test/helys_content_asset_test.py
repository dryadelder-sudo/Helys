"""Original asset inventory contract; run from checkout root."""
import csv
import hashlib
from pathlib import Path
import unittest

ROOT = Path(__file__).resolve().parents[1]
MANIFEST = ROOT / "Source/two_fronts/catalog/ASSET_GIT_SHA1.tsv"

class ContentAssets(unittest.TestCase):
    def test_exact_original_asset_blobs(self):
        with MANIFEST.open(newline="") as stream:
            rows = list(csv.DictReader(stream, delimiter="\t"))
        self.assertEqual(len(rows), 201)
        expected = set()
        for row in rows:
            path = row["path"]
            self.assertTrue(path.startswith("assets/two_fronts/"))
            self.assertNotIn(path, expected)
            expected.add(path)
            data = (ROOT / path).read_bytes()
            self.assertEqual(len(data), int(row["bytes"]), path)
            key = hashlib.sha1(f"blob {len(data)}\0".encode() + data).hexdigest()
            self.assertEqual(key, row["gitBlobSha1"], path)
        actual = {p.relative_to(ROOT).as_posix() for p in (ROOT / "assets/two_fronts").rglob("*") if p.is_file()}
        self.assertEqual(actual, expected)
        cmake = (ROOT / "CMake/Assets.cmake").read_text()
        packaged = [line.strip() for line in cmake.splitlines() if line.strip().startswith("two_fronts/")]
        self.assertEqual(len(packaged), len(set(packaged)))
        self.assertEqual({"assets/" + p for p in packaged}, expected)

    def test_native_data_capacity_before_activation(self):
        def data_rows(path):
            with (ROOT / path).open(newline="") as stream:
                return list(csv.reader(stream, delimiter="\t"))[1:]
        self.assertEqual(len(data_rows("assets/txtdata/classes/classdat.tsv")), 6)
        self.assertEqual(len(data_rows("mods/hf/txtdata/classes/classdat.tsv")), 6)
        self.assertEqual(len(data_rows("assets/txtdata/items/itemdat.tsv")), 168)
        self.assertEqual(len(data_rows("assets/txtdata/items/unique_itemdat.tsv")), 90)
        self.assertEqual(len(data_rows("mods/hf/txtdata/items/unique_itemdat.tsv")), 110)
        base = "Source/two_fronts/catalog/items/"
        counts = {"two_fronts_sono.tsv":15,"two_fronts_horizon.tsv":3,"two_fronts_resonance.tsv":1,"two_fronts_defense.tsv":5,
                  "two_fronts_unique.tsv":30,"two_fronts_horizon_unique.tsv":6,"two_fronts_resonance_unique.tsv":1,"two_fronts_defense_unique.tsv":5}
        for filename, count in counts.items():
            self.assertEqual(len(data_rows(base + filename)), count, filename)

if __name__ == "__main__":
    unittest.main()
