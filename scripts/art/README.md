# Inferno art set

`python scripts/art/make_assets.py` regenerates everything into `resource/texture` (no packages needed).
Add group names to redo only part of it: `hero layered cinder husk weapons fx props tiles ui sky far mid near embers`.
Hand edits to the PNGs are overwritten when their group is regenerated.

Colour ramps are at the top of `pix.py`; change one there and every asset using it follows.

## Animated sheets

Rows are states and columns are frames, as `SpriteStateMachine(rows, columns)` expects.

| File | Frame | Rows x columns | `setTexturesCount` |
|---|---|---|---|
| `character/Penitent/Penitent.png` | 48x48 | 9 x 8 | `{6, 8, 6, 4, 6, 2, 4, 6, 6}` |
| `character/Penitent/Penitent_layered.png` | 48x48 | 11 x 8 | see below |
| `weapon/held/*.png` (guns) | 48x48 | 3 x 6 | `{1, 4, 6}`: idle, fire, reload |
| `weapon/held/soul_cleaver.png` | 96x96 | 1 x 7 | blade and trail, matches the slash row |
| `entity/Husk.png` | 80x64 | 5 x 8 | `{6, 8, 8, 2, 6}` |
| `entity/CinderSkull.png` | 64x64 | 5 x 6 | `{6, 6, 6, 2, 6}` |
| `ui/multiplier_hex.png` | 64x64 | 5 x 4 | `{4, 4, 4, 4, 4}`, row = multiplier level |
| `ui/digits.png` | 14x20 | 2 x 12 | glyphs `0123456789,x`, rows bone / ember |
| `ui/judgement.png` | 96x16 | 3 x 1 | rows MISS / GOOD / PERFECT |
| `ui/crosshair_beat.png` | 25x25 | 1 x 3 | normal / good shot / perfect shot |
| `ui/beat_ring.png` | 55x55 | 3 x 24 | rows beat / reload / press mark, column = radius - 1 |
| `ui/beat_chevron.png` | 16x32 | 2 x 1 | rows normal / on beat |
| `particle/tracer_ember.png` | 48x68 | 1 x 5 | same layout as `gunshot2.png` |
| `particle/muzzle_flash.png` | 48x48 | 1 x 5 | |
| `particle/impact_spark.png` | 32x32 | 1 x 6 | |
| `particle/beat_ring.png` | 64x64 | 1 x 6 | |
| `particle/explosion.png` | 64x64 | 1 x 9 | |
| `prop/torch.png` | 32x48 | 1 x 8 | |
| `prop/cage_brazier.png` | 32x80 | 1 x 8 | |
| `prop/health_crystal.png` | 48x48 | 1 x 6 | |
| `prop/skull_urn.png` | 48x48 | 1 x 4 | |

`Penitent_layered.png` is the sheet the game uses. It has two extra rows, 9 slash (7 frames) and 10 dash (3 frames),
and its idle, run and jump rows have no arms, because those are drawn with the gun. Guns turn around the shoulder, which is the
centre of their frame and must sit on the shoulder of the body. The `layered` group prints the shoulder position for every
frame; if you change those poses, copy the numbers to the top of `Player.cpp`. `layered` reads `Penitent.png`, so run `hero` first.

The player sheet keeps the row order of `PlayerStates` and the size of `Biker.png`, and faces right.
Enemy rows: 0 idle, 1 death, 2 move, 3 hurt, 4 attack. Enemies face left, weapons point right.
Set `commonStates[STATE_HURT] = 3` in the enemy's constructor.

## Single images

- `weapon/`: 48x48 each.
- `tile/`: 32x32, except `iron_grate.png` (33x15, same as `metal_slab.png`).
- `ui/hud_bar_*.png`: 256x48. Draw frame, then health and ultimate, all at the same transform.
- `background/ParallaxInferno/`: six 640x240 layers, drawn in numbered order (except the haze, which goes behind the embers), seamless in x.
