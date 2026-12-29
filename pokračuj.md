# Pokračuj — HELYS

Načti AGENTS.md, PROJECT_STATE.md, BUILD.md, DEVELOPMENT.md, ROADMAP.md, LICENSE.md a ci/android/README.md. Potom zkontroluj skutečný main HEAD a poslední Actions run, pokud je vyžádán. Nevyvíjej starý Helys Engine; HELYS je samostatný mód nad dodaným v1.2. Android hlavní, Windows sekundární v jednom repozitáři.

První cíl: stabilizovat funkční mód na mobilu (bez Vulkanu). Jeden schválený Android job Build + LGPL Relink + Sign, stejné trvalé podepisování pro všechny další aktualizace; po spuštění pošli odkaz a nepolluj. Drive obnoven; ověřené buildy a WIP zdroj zvlášť. Stav a další akce v PROJECT_STATE.md; nehádej výsledky CI a nečerpej staré experimenty.

Aktuální kandidát: [Android build #1](https://github.com/dryadelder-sudo/Helys/actions/runs/52514620216), zdroj `11f2eec8b760fdf1ef3730cbf12a456b818f3888`, dispatch potvrzen; žádný další build ani polling.

Výsledek buildu #1: SUCCESS, včetně LGPL relinku i trvalého podpisu. APK artefakt 18141433825, source kit 18142247165. Uživatel potvrdil základní funkčnost 0.0; úplné QA a aktualizace čekají. Detaily a další akce v PROJECT_STATE.md. Žádný nový build.

Mobil: 0.0 podle správce funguje jako v1.2, ID balíčku správné, jen lokalizovaný název byl DevilutionX. Odstraněny překlady app_name, nově jedna značka Helys; další build jen po schválení. Zděděný bug otáčení byl analyzován a zdrojová oprava připravena.

**Aktuální priorita:** nejdřív funkční Helys mód na stávajícím rendereru, Vulkan až v budoucnu po ověřeném funkčním checkpointu. Joystick v 0.0 funguje, touch-look ne (zděděno z 1.2). Nová oprava směruje volný dotyk do FPS kamery po přednostní obsluze joysticku/HUD, bez simulované myši. Otestovat současný pohyb a otáčení, panely, uvolnění prstu, mapu a focus. CI ani mobil zatím neověřily změnu; nový build jen na pokyn.

**Audit:** nejdřív načti INHERITED_MOD_AUDIT.md. Stabilní DevX 1.5.5 je pouze referenční srovnání; aktivní základ Kayo 1.2 = DevX 1.6.0-dev. Využij zděděné TSV/Lua/mod cesty pro originální Helys obsah. Zálohujeme 0.0 a WIP odděleně; žádný nový build.

Ověřené Drive zálohy: 0.0 (APK, LGPL kit a kompletní Git historie) a zvlášť WIP `a974a9a` (zdroj, celá historie, audit). Ověřené SHA-256, MD5, owner-only a obnovení obou Git bundle. Přesné odkazy a hashe v PROJECT_STATE.md. Bez nového buildu.

**Vulkan salvage:** načti [VULKAN_SALVAGE_AUDIT.md](VULKAN_SALVAGE_AUDIT.md) před budoucí GPU etapou. Starý engine pouze jako zdroj modulů loader/swapchain/memory/pipelines/diagnostiky, nikoliv zdroj světa nebo bridge. Audit připraven, implementace až po funkčním checkpointu a schválení; žádný nový build.

**Zachráněná Vulkan infrastruktura:** `Source/vulkan/README.md` — skutečné oddělené moduly loader, device, swapchain, memory/upload, diagnostické časování a present kontrakt, dva host testy PASS; zatím není připojena do CMake ani herního rendereru. Bez nového APK/EXE. Cache materiálů a pipelines až s Kayo-native vstupy. Pokračovat nejprve funkcionalitou módu.

**Přenos obsahu:** načti HELYS_CONTENT_PORT.md. Skupiny Diablo/Hellfire/Helys vráceny do zdrojové nabídky; Marine ID6 zatím nepovolený. Původní registry/pravidla a katalog připravené v Source/two_fronts, devět C++ host testů PASS. Nativní UI neověřeno buildem. Další krok je mapování ID/save/aktivačních dat a originálního Marine artu, potom zbraně/Horizon/zbroje/Resonance. Bez Vulkan práce a bez nového buildu.

**M1 hotovo:** 201 původních assetů, shodné Git blob hashe, asset CMake inventory, motion/scale/palety a nativní plán ID. Tři další C++ a Python kapacitní test PASS. Načti HELYS_CONTENT_PORT.md M1 – další M2 nativní registry a uložené hry; Marine stále není aktivní, žádné nové buildy. Nekopírovat legacy renderer nebo FirstPersonArchitecture*.

**FPS boj:** načti FPS_COMBAT_PORT.md. Změna v KAYO fp_controls pro pohyb během nativní střelby v lokálním FPS dungeonu (zatím luk), testovaný gate; staged dual talent/pistol/sniper/Gatling trigger intent. Firearm runtime a dualwield dosud neaktivní; nezapomenout M2–M4, samostatné ruce, dotyky, hold-to-fire, zaměřování, mana/cadence a kolize. Bez nového buildu a Vulkan zásahů.

**Výbava – ověřeno proti Engine c2629aa:** FPS_COMBAT_PORT.md equipment parity. Zachovat přesně třídní matice, 15 Firearm základů (30 unique variant), Horizon = Shield, oba Godlike gun = jakákoli dual kombinace u všech tříd, Godlike výjimka gun/shield při platném vybavení, bez zoomu u mixed sniper. Native Firearm typ + vlastní affix pool stále M2; test katalogu a původní equip matrix PASS. Bez buildu.

**Sono:** staré letící projektily pro Sono nepřenášet; později společný beam ray generator (Sono-Laser/Plasma/Resonance), viz FPS_COMBAT_PORT.md. Zachovat per-hand cadence/mana/damage a KAYO kolize. Conventional hitscan a nativní zbraně/kouzla neměnit; Gravity dořešit později. Teď jen plán, bez buildu.

**Rozsahy statů:** STAT_RANGE_AUDIT.md — ověřené limity a rizika ukládání, přetečení, UI, XP a levelů. Před aktivací Godlike efektů vyřešit rozšířený formát a aritmetiku, výši limitů schválí maintainer. Zatím žádná změna runtime/buildu.

**Resist:** raw >=200 % = skutečná imunita daného elementu, vyhodnotit před penetrací; penetrace imunitu nesnižuje. Pod hranicí funguje běžná penetrace, zbytek detailů dořešit. STAT_RANGE_AUDIT.md, zatím bez implementace/buildu.

**Potvrzeno:** 64bit RPG staty (XP unsigned, level uint32), adaptivní formát UI a přesná čísla v detailu, staré savy nemusí být kompatibilní, nové musí fungovat. Viz STAT_RANGE_AUDIT.md. Implementace zatím neprovedena.

**Opravené pravidlo:** bez štítu elemental resist >=200 % imunita, nad 200 % reflect; se štítem při platném bloku nad 100 % fyzické -> HP, elementální -> mana, žádný reflect z této mechaniky. Overflow fyzické HP -> mana, elementální mana -> HP. Koeficient reflectu upřesnit. Viz STAT_RANGE_AUDIT.md; implementace čeká.

**Infinite Bottle:** přebytek po naplnění HP i many ze shield overflow uložit jako energii do nové lahve; ruční použití doplňuje přesně chybějící HP/mana a odečítá pouze skutečně využitou energii. Nový save, žádné duplikace. Detaily přístupu a nedostatečné zásoby upřesnit. STAT_RANGE_AUDIT.md, zatím plán.

**Infinite Bottle ekonomika schválena:** 1 lahev při startu každé postavy, 1 slot, koupené potion automaticky přelévat, Full Healing/Mana max 10k každá, Full Rejuv max 20k (10k HP + 10k mana, podle aktuálních maxim). Bojové přetékání bez tohoto limitu. Nepřidávat energii dvakrát. Dokumentace, bez buildu.

**Pasivní regen:** nejdřív HP/mana, přebytek do Infinite Bottle jen pod společným limitem maxHP*HPRegen/100 + maxMana*ManaRegen/100. Boj/koupě mohou limit překročit, nic nemazat. Základní rychlost regen a nové potion caps ještě upřesnit. Bez implementace.

**Regen koeficienty schváleny:** 1 % maxu/s + třídní koeficient z VIT/MAG, násobit (1+bonus/100). Přesná matice v STAT_RANGE_AUDIT.md. Pasivní regen (i do lahve) pouze mimo boj, ostatní zdroje energie samostatné. Upřesnit combat exit a mapování regen ratingu pro limit rezervy. Bez buildu.

**Leech:** Life Steal a Mana Steal přímo do Infinite Bottle, žádný okamžitý heal/mana. Ruční kliknutí, combat energy mimo pasivní limit. Shield Block a pasivní regen beze změny. Viz STAT_RANGE_AUDIT.md. Bez buildu.

**Výpočet Steal:** skutečná ztráta HP cíle po mitigaci a s limitem zbývající HP před zásahem * steal%/100. Overkill neposkytuje energii, >100% steal povoleno. Multi-hit nepřipisovat dvakrát, blocked/immune = 0. Viz STAT_RANGE_AUDIT.md.

**Reflect schválen:** pouze bez štítu a raw resist >=200 %, reflect% = max(0, resist-200-penetrace), bez stropu 100 %; průnik neprolamuje imunitu. Nezacyklit reflect, se štítem pouze schválená absorpce. STAT_RANGE_AUDIT.md, implementace čeká.

**Anti-blocklock 2D/ISO:** Emergency Phase Shift. Teleport naučený lvl 3+, DEX/MAG >50, 10 bloků rychle za sebou; hledat bezpečnou blízkou dlaždici, pak schody zpět, předchozí patro nebo bezpečný protilehlý roh. Nikdy schody dolů/nová lokace. Viz FPS_COMBAT_PORT.md. Časové hranice a fallback validace čekají.

**Phase Shift fallback 4:** pouze bezpečný vzdálený/protilehlý roh, kterým postava již osobně prošla; samotné odhalení minimapy nestačí. Žádné neznámé lokace.

**Phase Through:** únikový pohyb skrz monstra (ne zdi), nepřátelé stále zasahují a mohou zabít; hráč během fáze nemůže útočit. Aktivace/délka a bezpečné ukončení/fallback upřesnit. FPS_COMBAT_PORT.md, zatím bez buildu.

**Korekce Phase Through (platí, předchozí teleport roadmapa zrušena):** žádný teleport ani přechod patra; Fastest Hit Recovery + Fastest Block + >=100% Block Chance (interpretace podmínky, upřesnit), 10 rychlých bloků trigger pokud nezměněn; pohyb skrz monstra, možnost blokovat a zemřít, žádný útok, přetok bloku během fáze přímo do lahve. Mimo fázi původní routing. FPS_COMBAT_PORT.md aktuální pravidlo.
