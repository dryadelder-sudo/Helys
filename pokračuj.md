# Pokračuj — HELYS

Načti AGENTS.md, PROJECT_STATE.md, BUILD.md, DEVELOPMENT.md, ROADMAP.md, LICENSE.md a ci/android/README.md. Potom zkontroluj skutečný main HEAD a poslední Actions run, pokud je vyžádán. Nevyvíjej starý Helys Engine; HELYS je samostatný mód nad dodaným v1.2. Android hlavní, Windows sekundární v jednom repozitáři.

První cíl: stabilizovat funkční mód na mobilu (bez Vulkanu). Jeden schválený Android job Build + LGPL Relink + Sign, stejné trvalé podepisování pro všechny další aktualizace; po spuštění pošli odkaz a nepolluj. Drive zatím pozastavený; checkpoint až po uživatelově ověření, archivace později. Stav a další akce v PROJECT_STATE.md; nehádej výsledky CI a nečerpej staré experimenty.

Aktuální kandidát: [Android build #1](https://github.com/dryadelder-sudo/Helys/actions/runs/52514620216), zdroj `11f2eec8b760fdf1ef3730cbf12a456b818f3888`, dispatch potvrzen; žádný další build ani polling.

Výsledek buildu #1: SUCCESS, včetně LGPL relinku i trvalého podpisu. APK artefakt 18141433825, source kit 18142247165. Ověření přímo na mobilu ještě zbývá. Detaily a další akce v PROJECT_STATE.md. Žádný nový build.

Mobil: 0.0 podle správce funguje jako v1.2, ID balíčku správné, jen lokalizovaný název byl DevilutionX. Odstraněny překlady app_name, nově jedna značka Helys; další build jen po schválení. Existující Android bug upřesnit.

**Aktuální priorita:** nejdřív funkční Helys mód na stávajícím rendereru, Vulkan až v budoucnu po ověřeném funkčním checkpointu. Joystick v 0.0 funguje, touch-look ne (zděděno z 1.2). Nová oprava směruje volný dotyk do FPS kamery po přednostní obsluze joysticku/HUD, bez simulované myši. Otestovat současný pohyb a otáčení, panely, uvolnění prstu, mapu a focus. CI ani mobil zatím neověřily změnu; nový build jen na pokyn.
