# Helys shared energetic weapon model source
Maintainer-approved GLBs are byte-identical to modely.zip (see runtime
energy-models.json for SHA-256 and exact triangle counts). Run
`python3 tools/weapon-models/import.py` from the repository root to regenerate;
optionally pass the original zip as the sole argument.
HWM2 uses a uniform source scale, right-handed (-Y,+X,+Z) transform,
32-bit little-endian floats, all original triangles, three material roles
(graphite, ceramic, plasma), independent rotor bit, 18 named local attachment
slots. Original GLBs ship in the source kit only; the three runtime HWM2
assets are shared by all T2–T5 items. Existing T1 HWM1 assets remain unchanged.

`assets/two_fronts/models/energy-palette.txt` is provisional, not approved.
First value: CPU effect quality 0 (minimal), 1 (default), 2 (higher ray width).
Next four lines: RGB energy, RGB ceramic, RGB metal, roughness/metallicity pairs (metal, ceramic, orb),
base emissivity (not baked geometry). CPU palette rendering approximates
PBR and glow; no framebuffer postprocess bloom or distortion. Attachment
slots for an absent optic/single-barrel extras are compatibility placeholders,
not invented geometry. Trigger/optic/grip positions are authored mesh centers.

Real isolated DEBUG headless sweep (private data never in artifacts):
`bash tools/weapon-models/headless.sh BUILD_DIR DATA_DIR FIXTURE_DIR NEW_OUTPUT_DIR full`.
The supplied disposable Marine fixture must already be selectable via three
native Return key presses. Omit `full` for the shorter pose/tier sweep.
Exact-mana captures are viewport-only native renderer calls before the
simulation (including Bottle/regen) can refill the player; full `frame:`
images include native HUD. These are frame-driven, not tick-exact.
