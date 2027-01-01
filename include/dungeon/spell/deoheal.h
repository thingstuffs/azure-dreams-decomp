#ifndef DUNGEON_SPELL_DEOHEAL_H
#define DUNGEON_SPELL_DEOHEAL_H
#include "engine/scene.h"
#include "dungeon/level/tile_flags.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "shared/gpu_packets.h"
#include "shared/game_work.h"
#include "shared/object_flags.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "sdk/libc.h"
#include "dungeon/level.h"
#include "dungeon/effect.h"
#include "dungeon/effect/spell_effect.h"
struct RadialTargetSpellBody;

typedef struct OwnerCounterSpriteBody {
    struct RadialTargetSpellBody *owner;
} OwnerCounterSpriteBody;

typedef struct RadialHeightSpriteBody {
    struct RadialTargetSpellBody *owner;
    s16 height_offset;
    s16 height_step;
    u16 origin_x, origin_y, origin_z;
} RadialHeightSpriteBody;

/* Bounds for the rings drawn from RadialTargetSpellBody.ring_heights. */
enum RadialTargetRings {
    DEOHEAL_LAST_RING = 7, /* Begin the height updates and spacing at the last ring in the array */
    DEOHEAL_RING_COUNT = 8, /* Limit the growing, full and shrinking displays to the available rings */
};

#define DEOHEAL_RING_DRAW_REQUESTED 0x1

/* Body of the spell update_deoheal_spell runs (the module entry): the spell effect header, then the
 * routine's own state. draw_radial_target_rings, installed on the same node, and the three ring drawers it calls
 * read it too. */
typedef struct RadialTargetSpellBody {
    SpellEffectHeader spell;
    u16 ring_draw_flags;
    s16 direction;
    s16 timer;
    s16 duration;
    s16 child_updates;
    s16 phase_ticks;
    u16 ring_height_step;
    s16 ring_heights[DEOHEAL_RING_COUNT];
    s16 pad2A;
    ObjectNodeHeader *effects[10];
} RadialTargetSpellBody;
#include "dungeon/effect/screen.h"
#include "sdk/abs.h"
#include "sdk/libgpu.h"
#include "dungeon/system.h"
#include "engine/node/registration.h"
#include "dungeon/effect/sprite/shared_entries.h"
#include "sdk/libgte.h"
#include "shared/scratchpad.h"
extern u8 shaded_line_color_scale_table[];
void apply_random_wind_hp_gain(ActorRecord *entity, s32 variant, ActorRecord *source);
void write_fixed_palette_pixels(void);
void animate_sprite_once_counting_for_owner(OwnerCounterSpriteBody *effect, ObjectPosition *unused_position,
                                            SpriteFrameState *sprite);
ObjectNodeHeader *create_owner_counter_sprite_effect(RadialTargetSpellBody *owner, ObjectPosition *origin);
void update_height_offset_and_placement(RadialHeightSpriteBody *body, ObjectPosition *position,
                                        SpriteFrameState *sprite);
ObjectNodeHeader *create_radial_height_offset_effect(RadialTargetSpellBody *owner, ObjectPosition *origin,
                                                     s16 height_offset, s16 frame);
s32 queue_shaded_line_segments(RadialTargetSpellBody *unused_0, ObjectPosition *origin, SpriteFrameState *unused_sprite,
                               s16 point_scale, s16 plane_z, s32 *points, u8 intensity, s16 color_phase);
s32 queue_height_offset_rings(RadialTargetSpellBody *body, ObjectPosition *position, SpriteFrameState *sprite);
s32 queue_phase_shifted_rings(RadialTargetSpellBody *body, ObjectPosition *position, SpriteFrameState *sprite);
s32 draw_remaining_shaded_rings(RadialTargetSpellBody *effect, ObjectPosition *position, SpriteFrameState *sprite);
s32 draw_radial_target_rings(RadialTargetSpellBody *body, ObjectPosition *position, SpriteFrameState *sprite);
void update_deoheal_spell(RadialTargetSpellBody *body, ObjectPosition *position, SpriteFrameState *sprite);
#endif
