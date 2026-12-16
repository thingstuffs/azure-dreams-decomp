#include "modules/dungeon_ovl_18a0800/endpoint_creation.h"
#include "shared/audio_commands.h"
#include "dungeon/effect/shade.h"
#include "dungeon/effect/travel_callbacks_api.h"

/* Staged effect travel and impact with timed fading and owner completion tracking. */
#include "modules/dungeon_ovl_18ac800.h"
#include "dungeon/effect/travel.h"
#include "shared/entity_height_offsets.h"
#include "common.h"
#include "shared/slus_callbacks.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "dungeon/system.h"
#include "shared/dungeon_height_query.h"

/* The module's entry pointer: the first word of its read-only data, at the row's own address
 * (retail 0x80024000, the row symbol add_flag_adjusted_target_value).  The state table of the switch below follows
 * it at 0x80024008 (gcc's .align 3 for jump tables), and the code starts after the table. */
void (*const dungeon_18ac800_entry)(FollowBrightenEffect *, ObjectPosition *, SpriteFrameState *) = follow_brighten;

/* Scales the coordinate by 64, adds the cell-center offset 32, and masks the result with 0xFFE0. */
static __inline__ s32 align_effect_coord(s32 coord)
{
    return ((coord << 6) + 32) & 0xFFE0;
}

/* Updates a moving effect through initialization, travel, impact, and fading. */
void follow_brighten(FollowBrightenEffect *self, ObjectPosition *motion, SpriteFrameState *part)
{
    u16 frame;
    ActorRecord *owner;
    ObjectNodeHeader *base;
    ObjectPosition *record;
    u8 *tail_page0;
    u8 *tail_page1;
    s32 velocity;
    register s32 state;
    SVECTOR offset;
    GpuRectBuffer rect;
    u32 color;
    u32 init_flags;
    u32 init_size;
    u8 *effect_params;
    u16 owner_flags;
    void *target_2;
    s32 position_3;
    s32 adjusted;
    s32 position_2;
    s32 adjusted_2;
    s32 height_3;
    s32 height_step;
    s32 height_2;
    s32 height_step_3;
    s32 y_2;
    s32 x_2;
    u8 old_x;
    s16 steps_left;
    u8 old_y;
    s32 height_step_2;

    owner = self->spell.caster;
    state = self->spell.phase;
    base = NODE_HEADER(owner);
    record = base->position;
    switch (state) {
    case 0:
        color = 0x00808080;
        init_flags = 0x01000340;
        init_size = 0x00200020;
        effect_params = D_80026484;
        part->color.unsigned_word = color;
        part->scale_y = 0x555;
        part->scale_x = 0x555;
        part->source = D_80026490;
        ((SignedWordView *)radial_effect_colors)->unk_00 = 0;
        ((SignedHalfView *)D_80026474)->unk_00 = 0;
        ((UnsignedWordView *)&particle_quad_count)->quad_count = 0;
        ((UnsignedHalfView *)&row_quad_top_color)->top_color = 0;
        ((UnsignedByteView *)&row_quad_bottom_color)->bottom_color = 0;
        owner_flags = owner->facing;
        *(u16 *)D_80026484 = 0x1010;
        ((MovingParameter *)effect_params)->outer_color = 0;
        self->direction = (owner_flags >> 9) & 7;
        rect.words[0] = init_flags;
        rect.words[1] = init_size;
        draw_textured_ellipse(effect_params - 12, &rect.rect, 1, 0);
        self->spell.phase++;
    case 1:
        if (get_sprite_attachment_vector(base->sprite->source,
                          base->sprite, &offset, 0) == 0) {
            if (!(base->sprite->flags & 0x8000)) {
                break;
            }
        }
        motion->x.w.i = record->x.w.i;
        motion->y.w.i = record->y.w.i;
        if (base->sprite->flags & 0x8000) {
            u16 height = record->z.w.i - 64;
            motion->z.w.i = height;
            self->height.w.i = height;
        } else {
            u16 height = record->z.w.i + offset.vz;
            motion->z.w.i = height;
            self->height.w.i = height;
        }
        if (!(*self->spell.context & 0x80)) {
            break;
        }
        if (!(self->flags & 4)) {
            register_node(NODE_HEADER(self), project_sprite_chain);
            part->tpage_abr = 32;
            part->color.c.b = 128;
            part->color.c.g = 128;
            part->color.c.r = 128;
            part->flags |= 0xC;
            self->flags |= 4;
        }
        target_2 = owner->target;
        if (target_2 != 0) {
            u8 y_3;
            s32 owner_coord;
            s32 record_coord;
            s32 tile_distance;
            SpriteFrameState *target_record;
            u8 x_3;
            ObjectPosition *target_part = NODE_HEADER(target_2)->position;
            self->target_x = target_part->x.w.i;
            self->target_y = target_part->y.w.i;
            self->target_z = target_part->z.w.i -
                                      entity_height_offsets[0];
            target_record = NODE_HEADER(owner)->sprite;
            x_3 = target_record->tile_x +
                   dir_step_x[self->direction];
            self->current_tile.tile.x = x_3;
            self->previous_tile.tile.x = x_3;
            y_3 = target_record->tile_y +
                   dir_step_y[self->direction];
            self->current_tile.tile.y = y_3;
            self->previous_tile.tile.y = y_3;
            owner_coord = owner->target_tile_x;
            record_coord =
                target_record->tile_x;
            if (owner_coord == record_coord) {
                owner_coord = owner->target_tile_y;
                record_coord = target_record->tile_y;
            }
            tile_distance = owner_coord - record_coord;
            tile_distance = abs(tile_distance);
            self->tiles_left = tile_distance + 1;
        } else {
            self->tiles_left = 8;
            self->target_x = motion->x.w.i;
            self->target_y = motion->y.w.i;
            self->target_z = owner->ground_height - 80;
        }
        motion->velocity_x.w.i =
            (dir_step_x[self->direction]) * 8;
        motion->velocity_y.w.i =
            (dir_step_y[self->direction]) * 8;
        self->spell.phase++;
        break;

    case 2:
        velocity = motion->velocity_x.v;
        position_3 = motion->x.v;
        position_3 += velocity;
        motion->x.v = position_3;
        adjusted = motion->velocity_x.v;
        position_3 = adjusted >> 4;
        adjusted += position_3;
        velocity = abs(adjusted);
        motion->velocity_x.v = adjusted;
        if (velocity > 0x200000) {
            s32 limit = -0x200000;
            if (adjusted > 0) {
                limit = 0x200000;
            }
            motion->velocity_x.v = limit;
        }
        velocity = motion->velocity_y.v;
        position_2 = motion->y.v;
        position_2 += velocity;
        motion->y.v = position_2;
        adjusted_2 = motion->velocity_y.v;
        position_2 = adjusted_2 >> 4;
        adjusted_2 += position_2;
        velocity = abs(adjusted_2);
        motion->velocity_y.v = adjusted_2;
        if (velocity > 0x200000) {
            s32 limit = -0x200000;
            if (adjusted_2 > 0) {
                limit = 0x200000;
            }
            motion->velocity_y.v = limit;
        }
        height_3 = self->height.v;
        height_step = (((s32)self->target_z << 16) - height_3) >> 4;
        self->height.v = height_3 + height_step;
        height_2 = motion->z.v;
        height_step_3 = (((s32)self->target_z << 16) - height_2) >> 4;
        motion->z.v = height_2 + height_step_3;
        motion->z.v += rsin((s32)self->frame_count
            << 7) << 6;
        create_effect_from_endpoints(motion, part);
        x_2 = motion->x.w.i;
        if (x_2 < 0) {
            x_2 += 63;
        }
        self->current_tile.tile.x = x_2 >> 6;
        y_2 = motion->y.w.i;
        if (y_2 < 0) {
            y_2 += 63;
        }
        self->current_tile.tile.y = y_2 >> 6;
        if (self->previous_tile.packed == self->current_tile.packed) {
            break;
        }
        if (owner->target != 0) {
            /* BYTES: Comparing both coordinates keeps the word loads and high-half masks. */
            if (owner->target_tile_x == self->current_tile.tile.x &&
                owner->target_tile_y == self->current_tile.tile.y) {
                ActorRecord *target;
                u16 next_state;
                u16 height;
                s32 snap_x = owner->target_tile_x;
                s32 snap_y;
                snap_x <<= 6;
                snap_x += 32;
                motion->x.w.i = snap_x;
                snap_y = owner->target_tile_y;
                snap_y <<= 6;
                snap_y += 32;
                motion->y.w.i = snap_y;
                motion->z.w.i = self->target_z;
                create_effect_from_endpoints(motion, part);
                target = owner->target;
                next_state = self->spell.phase + 1;
                height = target->ground_height;
                self->spell.phase = next_state;
                ((MovingHeight *)particle_target_height)->target_height = height;
                break;
            }
        }

        old_x = self->current_tile.tile.x;
        steps_left = self->tiles_left - 1;
        old_y = self->current_tile.tile.y;
        self->tiles_left = steps_left;
        self->previous_tile.tile.x = old_x;
        self->previous_tile.tile.y = old_y;
        if (steps_left != 0) {
            s32 x = align_effect_coord(self->current_tile.tile.x);
            s32 height = self->height.w.i;
            s32 y;
            y = align_effect_coord(self->current_tile.tile.y);
            if ((check_left_tile_and_center_height(x, y, height) << 16) == 0) {
                break;
            }
        }
        self->spell.phase = 16;
        break;

    case 3:
        ratan2(motion->velocity_x.w.i,
            motion->velocity_y.w.i);
        self->child =
            create_effect_object_groups(motion->x.w.i,
                motion->y.w.i,
                          motion->z.w.i);
        if (self->child == 0) {
            break;
        }
        if (owner->target != 0) {
            play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
        }
        self->spell.phase++;
    case 4:
        part->color.c.r -= part->color.c.r >> 2;
        part->color.c.g -= part->color.c.g >> 2;
        part->color.c.b -= part->color.c.b >> 2;
        if (!(self->child->flags & 0x8000)) {
            break;
        }
        if (owner->target != 0) {
            apply_conditional_target_effect(owner->target, self->spell.variant,
                owner);
        }
        g_dungeon_status.active_actor = 0;
        NODE_HEADER(self)->flags |= 0x8000;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        break;

    case 16:
        motion->x.v += motion->velocity_x.v;
        motion->y.v += motion->velocity_y.v;
        height_step_2 = ((s32)self->target_z << 16) -
                    motion->z.v;
        height_step_2 >>= 4;
        motion->z.v += height_step_2;
        part->color.c.r -= part->color.c.r >> 1;
        part->color.c.g -= part->color.c.g >> 1;
        part->color.c.b -= part->color.c.b >> 1;
        create_effect_from_endpoints(motion, part);
        if (part->color.c.r < 2) {
            self->spell.phase++;
        }
        break;

    case 17:
        if (staged_fade_count != 0) {
            break;
        }
        g_dungeon_status.active_actor = 0;
        NODE_HEADER(self)->flags |= 0x8000;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
    frame = self->frame_count;
    staged_fade_count = 0;
    self->frame_count = frame + 1;
}


/* Increment the object and global counters and flag the object after 256 counts. */
void advance_object_and_global_counters(u16 *object)
{
    u16 object_count;
    s32 counter;

    counter = (u16)staged_fade_count;
    object_count = object[13] + 1;
    counter++;
    object[13] = object_count;
    staged_fade_count = counter;
    if ((s16)object_count >= 0x101) {
        object[-1] |= 0x8000;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}
