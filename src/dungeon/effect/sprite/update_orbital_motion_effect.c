#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_flags.h"
#include "m2c_compat.h"
#include "records/Rec_D_80082E80.h"
#include "sdk/libgte.h"
#include "slus.h"
#include "dungeon/effect/sprite.h"

typedef struct S_818BD3B0_2 {
    s32 x; /* 0x00 */
    s32 y; /* 0x04 */
    s32 z; /* 0x08 */
    s32 center_x; /* 0x0C */
    s32 center_y; /* 0x10 */
    s32 center_z; /* 0x14 */
} S_818BD3B0_2;   /* arg1 in update_orbital_motion_effect */

#include "dungeon/effect/sprite/shared_entries.h"

/* Advance orbital motion, expire it at its duration, and update the object. */
void update_orbital_motion_effect(PhaseColoredOrbitBody *motion, S_818BD3B0_2 *position, SpriteFrameState *object) {
    s16 angle;
    s32 radius_product;
    s32 height_offset;
    u16 tick;
    FacingTravelSpell *owner;

    owner = motion->owner;
    owner->active_child_count = (u16) (owner->active_child_count + 1);
    tick = motion->elapsed_ticks + 1;
    motion->elapsed_ticks = tick;
    if (motion->lifetime < (s16) tick) {
        NODE_HEADER(motion)->flags |= 0x8000;
        object_flag_block.flags = object_flag_block.flags | OBJECT_REMOVE_PENDING;
        return;
    }
    height_offset = (s32) ((rcos((s16) tick << 7) >> 4) * motion->orbit_scale) >> 8;
    motion->wave_offset = (s16) height_offset;
    position->z = (s32) (position->center_z - (height_offset << 0x10));
    radius_product = (rsin((s16) motion->elapsed_ticks << 7) >> 4) * motion->orbit_scale;
    angle = motion->angle + 0x80;
    motion->angle = (u16) angle;
    motion->wave_offset = (s16) (radius_product >> 8);
    position->x = (s32) (position->center_x + (((rcos(angle) >> 4) * motion->wave_offset) << 8));
    position->y = (s32) (position->center_y + (((rsin((s16) motion->angle) >> 4) * motion->wave_offset) << 8));
    advance_sprite_animation_and_textures(object);
    if (object->flags & 0x6000) {
        select_record_entry_and_value(object, &shared_sprite_entries, 0);
    }
}
