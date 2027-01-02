#ifndef DUNGEON_MONSTER_ACTION_EFFECTS_H
#define DUNGEON_MONSTER_ACTION_EFFECTS_H

#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/sprite_source.h"

struct ActorRecord;
struct ObjectPosition;
struct SpriteFrameState;

/* Noise, Saber and Glacier compute depth bias relative to the source actor.
 * When Noise has a flute target, the sprite starts above the target and uses a fixed bias of 4. */
typedef struct TimedActorVisualEffectBody {
    /* PAD: Bytes 0x00-0x93, 0x98-0x9D, 0xA0-0xA1, 0xA4-0xA7 keep the body layout. Nothing uses them after the node is
     * cleared. */
    u8 pad_00[0x94];
    s16 source_facing_angle;
    s16 ticks_remaining;
    u8 pad_98[6];
    s16 secondary_ticks;
    u8 pad_A0[2];
    s16 use_linked_position;
    u8 pad_A4[4];
    struct ObjectPosition *reference_position;
} TimedActorVisualEffectBody;

/* The fading sprite starts offset from a point 20 units above the source and accelerates toward that point.
 * Only the horizontal distances from the source count for early removal. */
typedef struct ReturningSpriteEffect {
    SpriteColor color;
    u8 pad_04[4];
    s32 initial_color;
    u8 pad_0C[8];
    s16 effect_id;
    u8 pad_16[0x1C];
    s16 fade;
    s16 fade_duration;
    s16 origin_x;
    s16 origin_y;
    s16 origin_z;
    u8 pad_3C[4];
    s32 velocity_x, velocity_y, velocity_z;
    s32 acceleration_x, acceleration_y, acceleration_z;
} ReturningSpriteEffect;

void update_volcano_rock_summon(struct ActorRecord *body, struct ObjectPosition *position,
                                struct SpriteFrameState *sprite, struct ActorRecord *actor);
void create_tracked_attachment_sprite(struct ActorRecord *body, struct ObjectPosition *base_position,
                                      struct SpriteFrameState *unused_sprite);

/* Entry zero supplies both the growing preview and the tile actor it creates. */
extern SpriteSourceEntry volcano_rock_sprite_sources[];

#endif
