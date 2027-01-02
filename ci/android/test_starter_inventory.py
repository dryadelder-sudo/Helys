"""Starter placement must retain cursor art until the last native allocation."""
from pathlib import Path
import unittest
from test_hero_navigation import function_body

ROOT = Path(__file__).resolve().parents[2]


class StarterInventoryTest(unittest.TestCase):
    def test_all_starter_placements_precede_cursor_release(self):
        source = (ROOT / 'Source/items.cpp').read_text()
        body = function_body(source, 'void CreatePlrItems(Player &player)')
        self.assertEqual(body.count('InitCursor();'), 1)
        self.assertEqual(body.count('FreeCursor();'), 1)
        start, end = body.index('InitCursor();'), body.index('FreeCursor();')
        for call in ('CreateStartingItem(player, itemData)',
                     'AutoPlaceItemInBelt(player, item, true)',
                     'AutoPlaceItemInInventory(player, item)',
                     'AutoPlaceItemInInventory(player, goldItem)'):
            self.assertLess(start, body.index(call), call)
            self.assertLess(body.index(call), end, call)


if __name__ == '__main__':
    unittest.main()
