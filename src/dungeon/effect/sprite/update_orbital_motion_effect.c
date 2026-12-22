#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_flags.h"
#include "records/Rec_D_80082E80.h"
#include "sdk/libgte.h"
#include "slus.h"
#include "dungeon/effect/sprite.h"

#include "dungeon/effect/sprite/shared_entries.h"

/* The creator saves the orbit center in the three velocity slots. */
void update_orbital_motion_effect(PhaseColoredOrbitBody *motion, ObjectPosition *position, SpriteFrameState *sprite) {
    s16 angle;
    s32 radius_product;
    s32 height_offset;
    u16 tick;

    motion->owner->active_child_count++;
    tick = ++motion->elapsed_ticks;
    if (motion->lifetime < (s16) tick) {
        NODE_HEADER(motion)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        return;
    }
    height_offset = (s32) ((rcos((s16) tick << 7) >> 4) * motion->orbit_scale) >> 8;
    motion->wave_offset = height_offset;
    position->z.v = (s32) (position->velocity_z.v - (height_offset << 0x10));
    radius_product = (rsin((s16) motion->elapsed_ticks << 7) >> 4) * motion->orbit_scale;
    angle = motion->angle + 0x80;
    motion->angle = angle;
    motion->wave_offset = radius_product >> 8;
    position->x.v = (s32) (position->velocity_x.v + (((rcos(angle) >> 4) * motion->wave_offset) << 8));
    position->y.v = (s32) (position->velocity_y.v + (((rsin((s16) motion->angle) >> 4) * motion->wave_offset) << 8));
    advance_sprite_animation_and_textures(sprite);
    if (sprite->flags & SPRITE_ANIM_DONE) {
        select_record_entry_and_value(sprite, &shared_sprite_entries, 0);
    }
}
