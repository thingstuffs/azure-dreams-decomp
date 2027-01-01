#ifndef DUNGEON_EFFECT_HEAD_BANK_IMPORTS_H
#define DUNGEON_EFFECT_HEAD_BANK_IMPORTS_H
/*
 * Imports of the effect code at the start of the DUNGEON file. It was linked against another build: its calls
 * into the main executable land in the middle of functions or in data of the released game, and the calls named
 * 0x7010xxxx below reach local copies of init_emitter_colored_particle. The sector header points to the
 * constructor, and the callback it installs calls the initializer just before that constructor. The prefix
 * effects_ marks a routine of that build whose function is known; the comment beside its declaration gives the
 * address. The names with 0x70 are linked from places at 0x7FFExxxx, from where a call cannot reach 0x80xxxxxx:
 * func_7003A7C4 is effects_select_record_entry_and_value and func_7003CF18 is effects_alloc_flagged_object_node.
 * foreign-program: dungeon 0x0-0x15000
 */
#include "common.h"

struct ObjectNodeHeader;
struct SVECTOR;
struct DVECTOR;
struct ObjectPosition;
struct SpriteFrameState;
void func_7003A7C4(struct SpriteFrameState *, void *, u32);
void *func_7003CF18(u32);
void effects_register_node(struct ObjectNodeHeader *node,
                           s32 (*draw_callback)(void *, struct ObjectPosition *, struct SpriteFrameState *)); /* 0x80040A18 */
/* 0x8004136C */
s32 effects_project_sprite_chain(void *body, struct ObjectPosition *position, struct SpriteFrameState *sprite);
/* 0x8006F508 */
s32 effects_RotTransPers(struct SVECTOR *vertex, struct DVECTOR *screen, s32 *depth_cue, s32 *gte_flags);
s32 effects_rsin(s32); /* 0x8006DC5C */
s32 effects_rcos(s32); /* 0x8006DD28 */
s32 effects_rand(void); /* 0x800750E0 */
s32 effects_rand_resident(void); /* the same routine, for a caller that is linked where the older program had it */
struct EmitterParticleNode;
struct TimedParticleEmitter;
struct ObjectPosition;
struct SpriteFrameState;
struct FadingMotionParticleBody;

void func_7010AE28(struct EmitterParticleNode *, struct TimedParticleEmitter *, struct ObjectPosition *,
                   struct SpriteFrameState *);
void func_7010B30C(struct EmitterParticleNode *, struct TimedParticleEmitter *, struct ObjectPosition *,
                   struct SpriteFrameState *);
void func_7010B864(struct EmitterParticleNode *, struct TimedParticleEmitter *, struct ObjectPosition *,
                   struct SpriteFrameState *);
void func_7010BD54(struct EmitterParticleNode *, struct TimedParticleEmitter *, struct ObjectPosition *,
                   struct SpriteFrameState *);
void func_7010C274(struct EmitterParticleNode *, struct TimedParticleEmitter *, struct ObjectPosition *,
                   struct SpriteFrameState *);
void func_7010C7A8(struct EmitterParticleNode *, struct TimedParticleEmitter *, struct ObjectPosition *,
                   struct SpriteFrameState *);
void func_7010CD00(struct EmitterParticleNode *, struct TimedParticleEmitter *, struct ObjectPosition *,
                   struct SpriteFrameState *);
void func_7010D230(struct EmitterParticleNode *, struct TimedParticleEmitter *, struct ObjectPosition *,
                   struct SpriteFrameState *);
void func_7010D810(struct EmitterParticleNode *, struct TimedParticleEmitter *, struct ObjectPosition *,
                   struct SpriteFrameState *);
void effects_select_record_entry_and_value(struct SpriteFrameState *, void *, u32); /* 0x8003A7C4 */
struct TimedEmitterNode;
struct TimedEmitterNode *effects_alloc_flagged_object_node(u32); /* 0x8003CF18 */
/* Emitter update callbacks: each constructor installs the emitter of its own sector. */
void update_emitter_and_spawn_particles(struct TimedParticleEmitter *emitter, struct ObjectPosition *position,
                                        struct SpriteFrameState *sprite);
void emit_early_scattered_particles(struct TimedParticleEmitter *self, struct ObjectPosition *position,
                                    struct SpriteFrameState *sprite);
void spawn_scattered_emitter_particles(struct TimedParticleEmitter *emitter, struct ObjectPosition *position,
                                       struct SpriteFrameState *sprite);
void spawn_odd_tick_emitter_effects(struct TimedParticleEmitter *emitter, struct ObjectPosition *origin,
                                    struct SpriteFrameState *sprite);
void spawn_young_emitter_particles(struct TimedParticleEmitter *emitter, struct ObjectPosition *origin,
                                   struct SpriteFrameState *sprite);
void emit_scattered_particles_then_wait_to_expire(struct TimedParticleEmitter *self, struct ObjectPosition *position,
                                                  struct SpriteFrameState *sprite);

/* Particle updates: each emitter installs the one at the start of its own sector. */
void update_rising_fading_particle(struct FadingMotionParticleBody *effect, struct ObjectPosition *position,
                                   struct SpriteFrameState *sprite);
void update_damped_fading_particle(struct FadingMotionParticleBody *effect, struct ObjectPosition *position,
                                   struct SpriteFrameState *sprite);
void update_stretching_fading_particle(struct FadingMotionParticleBody *effect, struct ObjectPosition *position,
                                       struct SpriteFrameState *sprite);
void update_growing_spinning_particle(struct FadingMotionParticleBody *effect, struct ObjectPosition *position,
                                      struct SpriteFrameState *sprite);
void update_shrinking_spinning_particle(struct FadingMotionParticleBody *effect, struct ObjectPosition *position,
                                        struct SpriteFrameState *sprite);
/* the same update at the start of a second sector, 0x8010CEE0 */
void update_shrinking_spinning_particle_b(struct FadingMotionParticleBody *effect, struct ObjectPosition *position,
                                          struct SpriteFrameState *sprite);
void update_falling_spark_particle(struct FadingMotionParticleBody *effect, struct ObjectPosition *position,
                                   struct SpriteFrameState *sprite);
void update_jittering_fading_particle(struct FadingMotionParticleBody *effect, struct ObjectPosition *position,
                                      struct SpriteFrameState *sprite);
/* --- end of imports --- */

#endif
