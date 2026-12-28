#include "modules/dungeon_ovl_18a0800/endpoint_creation.h"
#include "shared/audio_commands.h"
#include "dungeon/effect/shade.h"
#include "shared/object_node_flags.h"
#include "shared/object_flags.h"
#include "shared/direction.h"
#include "dungeon/effect/travel_callbacks_api.h"
#include "dungeon/effect/sprite/create_radial_effect_from_source.h"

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
#include "dungeon/level/movement_limits.h"

/* The module's entry pointer, the first word of its read-only data. The state table of the switch below
 * follows it, and then the code. */
void (*const dungeon_18ac800_entry)(FollowBrightenEffect *, ObjectPosition *, SpriteFrameState *) = update_deomirror_spell;

/* Scales the coordinate by 64, adds the cell-center offset 32, and masks the result with 0xFFE0. */
static __inline__ s32 align_effect_coord(s32 coord)
{
    return ((coord << 6) + 32) & 0xFFE0;
}

/* Updates a moving effect through initialization, travel, impact, and fading. */
void update_deomirror_spell(FollowBrightenEffect *self, ObjectPosition *motion, SpriteFrameState *part)
{
    ActorRecord *owner;
    ObjectNodeHeader *base;
    ObjectPosition *record;
    s32 velocity;
    s32 state;
    SVECTOR offset;
    GpuRectBuffer rect;
    u32 color;
    u32 init_flags;
    u32 init_size;
    u8 *effect_params;
    u16 owner_flags;
    void *target_2;
    s32 position_3;
    s32 x_velocity;
    s32 position_2;
    s32 y_velocity;
    s32 height_3;
    s32 height_step;
    s32 motion_height;
    s32 motion_height_step;
    s32 y_2;
    s32 x_2;
    u8 old_x;
    s16 steps_left;
    u8 old_y;
    s32 target_height_step;

    owner = self->spell.caster;
    state = self->spell.phase;
    base = NODE_HEADER(owner);
    record = base->position;
    switch (state) {
    case BLOCKABLE_SPELL_BEGIN:
        color = COLOR_NEUTRAL;
        init_flags = 0x01000340;
        init_size = 0x00200020;
        effect_params = &glow_texture_ellipse_parameters.radius_x;
        part->color.word = color;
        part->scale_x = part->scale_y = 0x555;
        part->source = glow_texture_sprite_commands;
        path_effect_active_count = 0;
        path_effect_release_flag = 0;
        particle_quad_count = 0;
        row_quad_even_color.word = 0;
        row_quad_odd_color.word = 0;
        owner_flags = owner->creature.facing;
        /* BYTES: Both radii are stored as one halfword; two member stores change the code. */
        *(u16 *)&glow_texture_ellipse_parameters.radius_x = 0x1010;
        /* BYTES: The outer color is reached from the radii; the member of the parameters changes the code. */
        ((MovingParameter *)effect_params)->outer_color = 0;
        self->direction = FACING_DIRECTION(owner_flags);
        rect.words[0] = init_flags;
        rect.words[1] = init_size;
        draw_textured_ellipse(effect_params - 12, &rect, 1, 0);
        self->spell.phase++;
    /* fallthrough */
    case BLOCKABLE_SPELL_AIM:
        if (get_sprite_attachment_vector(base->sprite->source,
                          base->sprite, &offset, 0) == 0) {
            if (!(base->sprite->flags & SPRITE_OFFSCREEN)) {
                break;
            }
        }
        motion->x.w.i = record->x.w.i;
        motion->y.w.i = record->y.w.i;
        if (base->sprite->flags & SPRITE_OFFSCREEN) {
            u16 height = record->z.w.i - 64;
            motion->z.w.i = height;
            self->height.w.i = height;
        } else {
            u16 height = record->z.w.i + offset.vz;
            motion->z.w.i = height;
            self->height.w.i = height;
        }
        if (!(*self->spell.context & ACTION_SPELL_RELEASED)) {
            break;
        }
        if (!(self->flags & 4)) {
            register_node(NODE_HEADER(self), project_sprite_chain);
            part->tpage_abr = BLEND_ADD;
            part->color.c.r = part->color.c.g = part->color.c.b = COLOR_NEUTRAL_LEVEL;
            part->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
            self->flags |= 4;
        }
        target_2 = owner->creature.target;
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
            owner_coord = owner->creature.target_tile_x;
            record_coord =
                target_record->tile_x;
            if (owner_coord == record_coord) {
                owner_coord = owner->creature.target_tile_y;
                record_coord = target_record->tile_y;
            }
            tile_distance = owner_coord - record_coord;
            tile_distance = abs(tile_distance);
            self->tiles_left = tile_distance + 1;
        } else {
            self->tiles_left = 8;
            self->target_x = motion->x.w.i;
            self->target_y = motion->y.w.i;
            self->target_z = owner->creature.ground_height - 80;
        }
        motion->velocity_x.w.i =
            (dir_step_x[self->direction]) * 8;
        motion->velocity_y.w.i =
            (dir_step_y[self->direction]) * 8;
        self->spell.phase++;
        break;

    case BLOCKABLE_SPELL_TRAVEL:
        velocity = motion->velocity_x.v;
        position_3 = motion->x.v;
        position_3 += velocity;
        motion->x.v = position_3;
        x_velocity = motion->velocity_x.v;
        position_3 = x_velocity >> 4;
        x_velocity += position_3;
        velocity = abs(x_velocity);
        motion->velocity_x.v = x_velocity;
        if (velocity > 0x200000) {
            s32 limit = -0x200000;
            if (x_velocity > 0) {
                limit = 0x200000;
            }
            motion->velocity_x.v = limit;
        }
        velocity = motion->velocity_y.v;
        position_2 = motion->y.v;
        position_2 += velocity;
        motion->y.v = position_2;
        y_velocity = motion->velocity_y.v;
        position_2 = y_velocity >> 4;
        y_velocity += position_2;
        velocity = abs(y_velocity);
        motion->velocity_y.v = y_velocity;
        if (velocity > 0x200000) {
            s32 limit = -0x200000;
            if (y_velocity > 0) {
                limit = 0x200000;
            }
            motion->velocity_y.v = limit;
        }
        height_3 = self->height.v;
        height_step = ((self->target_z << 16) - height_3) >> 4;
        self->height.v = height_3 + height_step;
        motion_height = motion->z.v;
        motion_height_step = ((self->target_z << 16) - motion_height) >> 4;
        motion->z.v = motion_height + motion_height_step;
        motion->z.v += rsin(self->frame_count
            << 7) << 6;
        create_fading_trail_segment(motion, part);
        x_2 = motion->x.w.i;
        if (x_2 < 0) {
            x_2 += TILE_SIZE - 1;
        }
        self->current_tile.tile.x = x_2 >> TILE_SHIFT;
        y_2 = motion->y.w.i;
        if (y_2 < 0) {
            y_2 += TILE_SIZE - 1;
        }
        self->current_tile.tile.y = y_2 >> TILE_SHIFT;
        if (self->previous_tile.tile.x == self->current_tile.tile.x && self->previous_tile.tile.y == self->current_tile.tile.y) {
            break;
        }
        if (owner->creature.target != 0) {
            /* BYTES: Comparing both coordinates keeps the word loads and high-half masks. */
            if (owner->creature.target_tile_x == self->current_tile.tile.x &&
                owner->creature.target_tile_y == self->current_tile.tile.y) {
                u16 height;
                s32 snap_x = owner->creature.target_tile_x;
                s32 snap_y;
                snap_x <<= TILE_SHIFT;
                snap_x += TILE_SIZE / 2;
                motion->x.w.i = snap_x;
                snap_y = owner->creature.target_tile_y;
                snap_y <<= TILE_SHIFT;
                snap_y += TILE_SIZE / 2;
                motion->y.w.i = snap_y;
                motion->z.w.i = self->target_z;
                create_fading_trail_segment(motion, part);
                height = owner->creature.target->creature.ground_height; self->spell.phase++;
                particle_target_height->target_height = height;
                break;
            }
        }

        old_x = self->current_tile.tile.x;
        old_y = self->current_tile.tile.y;
        steps_left = --self->tiles_left;
        self->previous_tile.tile.x = old_x;
        self->previous_tile.tile.y = old_y;
        if (steps_left != 0) {
            s32 x = align_effect_coord(self->current_tile.tile.x);
            s32 height = self->height.w.i;
            if (is_position_blocked_or_without_floor(x, align_effect_coord(self->current_tile.tile.y), height) == 0) {
                break;
            }
        }
        self->spell.phase = BLOCKABLE_SPELL_MISS;
        break;

    case BLOCKABLE_SPELL_IMPACT:
        ratan2(motion->velocity_x.w.i,
            motion->velocity_y.w.i);
        self->child =
            create_effect_object_groups(motion->x.w.i,
                motion->y.w.i,
                          motion->z.w.i);
        if (self->child == 0) {
            break;
        }
        if (owner->creature.target != 0) {
            play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
        }
        self->spell.phase++;
    /* fallthrough */
    case BLOCKABLE_SPELL_APPLY:
        part->color.c.r -= part->color.c.r >> 2;
        part->color.c.g -= part->color.c.g >> 2;
        part->color.c.b -= part->color.c.b >> 2;
        if (!(self->child->flags & NODE_REMOVE)) {
            break;
        }
        if (owner->creature.target != 0) {
            try_apply_wind_mirror_status(owner->creature.target, self->spell.variant,
                owner);
        }
        g_dungeon_status.active_actor = 0;
        NODE_MARK_REMOVE(self);
        break;

    case BLOCKABLE_SPELL_MISS:
        motion->x.v += motion->velocity_x.v;
        motion->y.v += motion->velocity_y.v;
        target_height_step = (self->target_z << 16) -
                    motion->z.v;
        target_height_step >>= 4;
        motion->z.v += target_height_step;
        part->color.c.r -= part->color.c.r >> 1;
        part->color.c.g -= part->color.c.g >> 1;
        part->color.c.b -= part->color.c.b >> 1;
        create_fading_trail_segment(motion, part);
        if (part->color.c.r < 2) {
            self->spell.phase++;
        }
        break;

    case BLOCKABLE_SPELL_END:
        if (staged_fade_count != 0) {
            break;
        }
        g_dungeon_status.active_actor = 0;
        NODE_MARK_REMOVE(self);
    }
    staged_fade_count = 0; self->frame_count++;
}


/* Count up the effect's ticks and staged_fade_count, and mark the effect for removal at 257 ticks. */
void expire_particle_ring_after_delay(RadialColorEffectBody *effect)
{
    s16 ticks;
    s32 counter;

    counter = (u16)staged_fade_count;
    ticks = effect->ticks + 1;
    counter++;
    effect->ticks = ticks;
    staged_fade_count = counter;
    if (ticks >= 0x101) {
        NODE_MARK_REMOVE(effect);
    }
}
