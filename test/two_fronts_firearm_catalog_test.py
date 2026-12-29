"""Check original staged firearms, independent from native Bow and Shield."""
from collections import Counter
import csv
from pathlib import Path
import unittest

CATALOG = Path(__file__).resolve().parents[1] / "Source/two_fronts/catalog/items"

def rows(name):
    with (CATALOG / name).open(newline="", encoding="utf-8") as stream:
        return list(csv.DictReader(stream, delimiter="\t"))

class FirearmCatalogTest(unittest.TestCase):
    def test_firearm_families_and_unique_variants(self):
        guns = rows("two_fronts_sono.tsv")
        self.assertEqual(len(guns), 15)
        self.assertEqual(len({g["id"] for g in guns}), 15)
        self.assertEqual(Counter(g["shortName"] for g in guns),
                         {"Pistol": 5, "Sniper": 5, "Gatling": 5})
        for gun in guns:
            self.assertEqual(gun["class"], "Weapon")
            self.assertEqual(gun["itemType"], "Firearm")
            self.assertEqual(gun["equipType"],
                             "One-handed" if gun["shortName"] == "Pistol" else "Two-handed")
        base_ids = {g["uniqueBaseItem"] for g in guns}
        self.assertEqual(base_ids, {f"TF_UNIQUE_{i}" for i in range(15)})
        unique = rows("two_fronts_unique.tsv")
        self.assertEqual(len(unique), 30)
        self.assertEqual(Counter((u["uniqueBaseItem"], u["power0.value1"], u["power0.value2"]) for u in unique),
                         {(base, tier, tier): 1 for base in base_ids for tier in ("0", "1")})
        self.assertEqual(len({u["name"] for u in unique}), 30)

    def test_horizon_stays_shield(self):
        shields = rows("two_fronts_horizon.tsv")
        self.assertEqual(len(shields), 3)
        for shield in shields:
            self.assertEqual((shield["class"], shield["itemType"], shield["equipType"]),
                             ("Armor", "Shield", "One-handed"))
        base_ids = {s["uniqueBaseItem"] for s in shields}
        self.assertEqual(base_ids, {f"TF_HORIZON_{i}" for i in range(3)})
        unique = rows("two_fronts_horizon_unique.tsv")
        self.assertEqual(len(unique), 6)
        self.assertEqual(Counter((u["uniqueBaseItem"], u["name"]) for u in unique),
                         {(base, name): 1 for base in base_ids
                          for name in ("Helys Event Horizon", "Helys Guardian Horizon")})

if __name__ == "__main__":
    unittest.main()
