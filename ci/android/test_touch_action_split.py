"""Source-level guard for the native touch routes; runtime gestures use fp_autotest."""
from pathlib import Path
import unittest

ROOT = Path(__file__).resolve().parents[2]

def read(name):
    return (ROOT / 'Source' / name).read_text()

class TouchActionSplit(unittest.TestCase):
    def test_upstream_diamond_positions(self):
        # Kayo-b/DevilutionX1p v1.2 dff4f0c7, actual control positions.
        pad = read('controls/touch/gamepad.cpp')
        expected = {
            'primaryActionButtonArea': ('padButtonRight', '(padButtonTop + padButtonBottom) / 2'),
            'secondaryActionButtonArea': ('(padButtonLeft + padButtonRight) / 2', 'padButtonTop'),
            'spellActionButtonArea': ('padButtonLeft', '(padButtonTop + padButtonBottom) / 2'),
            'cancelButtonArea': ('(padButtonLeft + padButtonRight) / 2', 'padButtonBottom'),
        }
        for area, (x, y) in expected.items():
            with self.subTest(button=area):
                self.assertIn(f'{area}.position.x = {x};', pad)
                self.assertIn(f'{area}.position.y = {y};', pad)
                self.assertIn(f'{area}.radius = padButtonSize / 2;', pad)

    def test_inherited_diamond_does_not_dispatch_firearm(self):
        actions = read('controls/game_controls.cpp')
        self.assertNotIn('SetHelysFirearmButton', actions)
        self.assertIn('GameActionType_PRIMARY_ACTION', actions)
        self.assertIn('GameActionType_SECONDARY_ACTION', actions)
        self.assertIn('GameActionType_CAST_SPELL', actions)
        self.assertIn('SDLK_ESCAPE', actions)

    def test_fixed_hands_have_distinct_ownership_and_layout(self):
        pad = read('controls/touch/gamepad.cpp')
        handler = read('controls/touch/event_handlers.cpp')
        header = read('controls/touch/event_handlers.h')
        self.assertIn('hand == 0 ? padButtonLeft : padButtonRight', pad)
        self.assertIn('attack.area.position = { x, attackY }', pad)
        self.assertIn('attack.isUsable = [] { return HelysTouchWorldControls(); }', pad)
        self.assertIn('helysLeftAttackHandler(&virtualGamepad->helysAttackButtons[0])', header)
        self.assertIn('helysRightAttackHandler(&virtualGamepad->helysAttackButtons[1])', header)
        self.assertIn('SetHelysFirearmButton(hand == 1, true)', handler)
        self.assertIn('SetHelysFirearmButton(hand == 1, false)', handler)
        self.assertIn('IsFingerDown(event) && HelysTouchAttackAvailable(hand)', handler)
        self.assertNotIn('HelysTouchAction::Interact', handler)

    def test_renderer_and_interaction_are_split(self):
        render = read('controls/touch/renderers.cpp')
        self.assertNotIn('HelysFirearmControlsActive()', render)
        self.assertIn('VirtualGamepadState.helysAttackButtons[hand]', render)
        self.assertIn('primaryActionButtonRenderer.Render', render)
        self.assertIn('secondaryActionButtonRenderer.Render', render)
        self.assertIn('spellActionButtonRenderer.Render', render)
        self.assertIn('cancelButtonRenderer.Render', render)
        primary = read('controls/plrctrls.cpp').split('void PerformPrimaryAction()', 1)[1].split('void PerformPrimaryActionRelease()', 1)[0]
        self.assertIn('ControlDevice == ControlTypes::VirtualGamepad && HelysTouchWorldControls()', primary)
        self.assertIn('PerformSecondaryAction();', primary)
