# Mana Overcharge — approved, deferred (2026-12-30)

Maintainer accepted the design, **not a change of priority**. Do not implement/enable it ahead of 64-bit RPG and Infinite Bottle. No Overcharge source changes on the active RPG branch; the provisional scratch experiment is not a project checkpoint.

- Universal toggle/slider for every class; melee, bow, firearms and damaging spells. Range 1.0x–5.0x damage, steps 0.1x (integer tenths).
- Baseline 1x melee/bow are mana-free. Proposed nominal base costs approved: melee 1 MP, bow 2 MP, pistol 2 MP, gatling 1 MP, sniper 10 MP; existing mana cost for spells.
- For originally free attacks, continuous cost = nominal base * 2.5 * (damageMultiplier - 1); for originally mana-costing attacks, cost = base * (1 + 2.25 * (damageMultiplier - 1)). Thus at 5x damage cost reaches 10x respective base. Retain fixed-point mana units (1/64), no whole-MP rounding. Damage multiplier applies after offensive bonuses and before target defense, no change to cadence/cooldown; insufficient mana prevents attack. Snapshot and charge once per action/projectile or eligible volley; no double debit or free damage when capacity/fizzle/collision fails. Distinguish offensive spell vs utility and scroll/staff/skill cases before integration.
- Persist/configure slider appropriately when implemented. No headless until native RPG/Bottle complete. Remaining open UI placement and complex multi-hit semantics may be decided at implementation or confirmed with maintainer.
