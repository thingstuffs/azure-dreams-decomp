#ifndef DUNGEON_ITEM_CALLBACKS_API_H
#define DUNGEON_ITEM_CALLBACKS_API_H

struct ActorRecord;

/* create_return_magic_ascent_effect sets ascent_clock to 16 and retains its source actor.
 * Its installed ascent callback advances the phase and draws streaks, whose number (streak_count) grows to 96. */
typedef struct dungeon_return_magic_object {
    /* PAD: Bytes 0x00-0x49, 0x4E-0x51, 0x54-0x67 keep the body layout. Nothing uses them after the node is cleared. */
    unsigned char pad_00[0x4A];
    short phase;
    short ascent_clock;
    unsigned char pad_4E[4];
    short streak_count;
    unsigned char pad_54[0x14];
    struct ActorRecord *owner;
} ReturnMagicAscentBody;

struct OrbitingParticleBody;
struct ObjectPosition;
struct RadialParticleBurstBody;
struct SpriteFrameState;
void update_radial_burst_particle(struct RadialParticleBurstBody *body, struct ObjectPosition *position,
                                  struct SpriteFrameState *sprite);
void animate_orbiting_effect_particle(struct OrbitingParticleBody *body, struct ObjectPosition *position,
                                      struct SpriteFrameState *sprite);
void update_return_magic_ascent(ReturnMagicAscentBody *obj, struct ObjectPosition *position,
                                struct SpriteFrameState *sprite);

#endif
