#ifndef DUNGEON_EFFECT_HEAD_BANK_IMPORTS_H
#define DUNGEON_EFFECT_HEAD_BANK_IMPORTS_H
/*
 * Imports of the effect code at the start of the DUNGEON file. It was linked against another build: its calls
 * into the main executable (the names func_7003xxxx, func_7006xxxx, func_7007xxxx and func_8003xxxx) land in
 * the middle of functions or in data of the released game, and the calls named 0x7010xxxx below reach local
 * copies of init_emitter_colored_particle. The sector header points to the constructor, and the callback
 * it installs calls the initializer just before that constructor. Keep the encoded names. The prefix effects_
 * marks a routine of that build whose function is known; the comment beside its declaration gives the address.
 * foreign-program: dungeon 0x0-0x15000
 */
#include "common.h"

struct ObjectNodeHeader;
struct ObjectPosition;
struct SpriteFrameState;
void func_7003A7C4(void *, void *, s32);
void *func_7003CF18(s32);
void func_70040A18(struct ObjectNodeHeader *node, s32 (*draw_callback)()); /* register_node of that build */
/* 0x8004136C */
s32 effects_project_sprite_chain(void *body, struct ObjectPosition *position, struct SpriteFrameState *sprite);
s32 func_7006DC5C(s32);
s32 func_7006DD28(s32);
s32 func_700750E0(void);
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
void func_8003A7C4(void *, void *, u32);
void *func_8003CF18(u32);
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

/* Particle callbacks at the start of each sector. The first sector's orbit and fade routine is present as
 * advance_centered_fading_effect. */
void D_8010AA44(struct FadingMotionParticleBody *, struct ObjectPosition *, struct SpriteFrameState *);
void D_8010B008(struct FadingMotionParticleBody *, struct ObjectPosition *, struct SpriteFrameState *);
void D_8010B4EC(struct FadingMotionParticleBody *, struct ObjectPosition *, struct SpriteFrameState *);
void D_8010BA44(struct FadingMotionParticleBody *, struct ObjectPosition *, struct SpriteFrameState *);
void D_8010BF40(struct FadingMotionParticleBody *, struct ObjectPosition *, struct SpriteFrameState *);
void func_8010D440(struct FadingMotionParticleBody *, struct ObjectPosition *, struct SpriteFrameState *);
/* --- end of imports --- */

#endif
