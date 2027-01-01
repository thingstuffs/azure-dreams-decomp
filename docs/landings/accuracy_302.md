# ACCURACY 302

ACCURACY 302: shared records replace casts, small files are joined, conditions and loops are written plainly, adds C

## At a glance

| measure | before | after |
|---|---:|---:|
| pointer casts | 1 | 2 |
| prototypes | 15 | 7 |
| record types | 9 | 12 |
| unions | 0 | 0 |
| data types | 6 | 6 |
| casts in macros | 2 | 2 |
| together | 33 | 29 |
| unclassed disc bytes | 186,855 | 186,855 |

Every image was built and compared with the disc.

## Open points that are new

- `include/dungeon/monster/action_effects.h`, `TimedActorVisualEffectBody`
- `include/dungeon/monster/ghosh.h`, `GhoshBrightenBody`
- `include/dungeon/monster/noise/attack_particle.h`, `NoiseAttackParticleBody`
- `include/dungeon/monster/unicorn/update_tinted_sprite_effect.h`, `TintedSpriteEffectBody`
- `include/dungeon/spell/casting_and_effect_loading.h`, `ActiveSpellParameters`
- `include/shared/sound_volume.h`, `SoundVolumeScales`
- `src/dungeon/actor/effect/render_actor_sprite_parts.c`, `draw_actor_sprite_parts`
- `src/dungeon/spell/deomirror/create_fading_particle_ring.c`, `create_fading_particle_ring`
