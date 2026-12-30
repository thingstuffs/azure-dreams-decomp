#include "dungeon/effect/travel/create_fading_trail_segment.h"
#include "shared/audio_commands.h"
#include "dungeon/effect/shade.h"
#include "shared/object_node_flags.h"
#include "shared/object_flags.h"
#include "shared/direction.h"
#include "dungeon/effect/travel_callbacks_api.h"
#include "dungeon/spell/demirror.h"

/* Staged effect travel and impact with timed fading and owner completion tracking. */
#include "dungeon/spell/deomirror.h"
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
#include "dungeon/level/terrain_surface_height_api.h"
#include "shared/monster_ids.h"

/* The module's entry pointer, the first word of its read-only data. The state table of the switch below
 * follows it, and then the code. */
void (*const dungeon_18ac800_entry)(FollowBrightenEffect *, ObjectPosition *, SpriteFrameState *) = update_deomirror_spell;

#define ADVANCE_MIRROR_AXIS(position, velocity) { \
    (position).v += (velocity).v; \
    (velocity).v += (velocity).v >> 4; \
    if (abs((velocity).v) > 0x200000) { \
        (velocity).v = (velocity).v > 0 ? 0x200000 : -0x200000; \
    } \
}

/* FollowBrightenEffect.flags records sprite registration after the spell is released. */
enum DeomirrorFlags {
    DEOMIRROR_SPRITE_REGISTERED = 4, /* Register the released projectile with project_sprite_chain only once */
};

/* Updates a moving effect through initialization, travel, impact, and fading. */
void update_deomirror_spell(FollowBrightenEffect *self, ObjectPosition *motion, SpriteFrameState *part)
{
    ActorRecord *owner;
    ObjectNodeHeader *owner_base;
    ObjectPosition *owner_position;
    s32 state;
    SVECTOR offset;
    GpuRectBuffer rect;
    u8 *radii;
    SpriteColor *outer;
    u16 facing;
    void *target_actor;
    u8 current_tile_x;
    s16 steps_left;
    u8 current_tile_y;

    owner = self->spell.caster;
    state = self->spell.phase;
    owner_base = NODE_HEADER(owner);
    owner_position = owner_base->position;
    switch (state) {
    case BLOCKABLE_SPELL_BEGIN:
        radii = &glow_texture_ellipse_parameters.radius_x;
        outer = &glow_texture_ellipse_parameters.outer_color;
        part->color.word = COLOR_NEUTRAL;
        part->scale_x = part->scale_y = 0x555;
        part->source = glow_texture_sprite_commands;
        path_effect_active_count = 0;
        path_effect_release_flag = 0;
        particle_quad_count = 0;
        row_quad_even_color.word = 0;
        row_quad_odd_color.word = 0;
        facing = owner->creature.facing;
        /* BYTES: Both radii are stored as one halfword; two member stores change the code. */
        *(u16 *)radii = 0x1010;
        outer->word = 0;
        self->direction = FACING_DIRECTION(facing);
        rect.words[0] = RECT_WORD(0x340, 0x100);
        rect.words[1] = RECT_WORD(0x20, 0x20);
        draw_textured_ellipse(&glow_texture_ellipse_parameters, &rect, ELLIPSE_CLEAR_RECT, ELLIPSE_OPAQUE);
        self->spell.phase++;
    /* fallthrough */
    case BLOCKABLE_SPELL_AIM:
        if (get_sprite_attachment_vector(owner_base->sprite->source,
                          owner_base->sprite, &offset, 0) == 0) {
            if (!(owner_base->sprite->flags & SPRITE_OFFSCREEN)) {
                break;
            }
        }
        motion->x.w.i = owner_position->x.w.i;
        motion->y.w.i = owner_position->y.w.i;
        if (owner_base->sprite->flags & SPRITE_OFFSCREEN) {
            u16 height = owner_position->z.w.i - 64;
            motion->z.w.i = height;
            self->height.w.i = height;
        } else {
            u16 height = owner_position->z.w.i + offset.vz;
            motion->z.w.i = height;
            self->height.w.i = height;
        }
        if (!(*self->spell.context & ACTION_SPELL_RELEASED)) {
            break;
        }
        if (!(self->flags & DEOMIRROR_SPRITE_REGISTERED)) {
            register_node(NODE_HEADER(self), project_sprite_chain);
            part->tpage_abr = BLEND_ADD;
            part->color.c.r = part->color.c.g = part->color.c.b = COLOR_NEUTRAL_LEVEL;
            part->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
            self->flags |= DEOMIRROR_SPRITE_REGISTERED;
        }
        target_actor = owner->creature.target;
        if (target_actor != 0) {
            u8 first_tile_y;
            s32 target_tile;
            s32 caster_tile;
            s32 tile_distance;
            SpriteFrameState *owner_sprite;
            u8 first_tile_x;
            ObjectPosition *target_pos = NODE_HEADER(target_actor)->position;
            self->target_x = target_pos->x.w.i;
            self->target_y = target_pos->y.w.i;
            self->target_z = target_pos->z.w.i -
                                      entity_height_offsets[MONSTER_PLAYER];
            owner_sprite = NODE_HEADER(owner)->sprite;
            first_tile_x = owner_sprite->tile_x +
                   dir_step_x[self->direction];
            self->current_tile.tile.x = first_tile_x;
            self->previous_tile.tile.x = first_tile_x;
            first_tile_y = owner_sprite->tile_y +
                   dir_step_y[self->direction];
            self->current_tile.tile.y = first_tile_y;
            self->previous_tile.tile.y = first_tile_y;
            target_tile = owner->creature.target_tile_x;
            caster_tile =
                owner_sprite->tile_x;
            if (target_tile == caster_tile) {
                target_tile = owner->creature.target_tile_y;
                caster_tile = owner_sprite->tile_y;
            }
            tile_distance = target_tile - caster_tile;
            tile_distance = abs(tile_distance);
            self->tiles_left = tile_distance + 1;
        } else {
            self->tiles_left = SPELL_ASTRAY_TILE_LIMIT;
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
        ADVANCE_MIRROR_AXIS(motion->x, motion->velocity_x);
        ADVANCE_MIRROR_AXIS(motion->y, motion->velocity_y);
        self->height.v += ((self->target_z << 16) - self->height.v) >> 4;
        motion->z.v += ((self->target_z << 16) - motion->z.v) >> 4;
        motion->z.v += rsin(self->frame_count
            << 7) << 6;
        create_fading_trail_segment(motion, part);
        self->current_tile.tile.x = motion->x.w.i / TILE_SIZE;
        self->current_tile.tile.y = motion->y.w.i / TILE_SIZE;
        if (self->previous_tile.tile.x == self->current_tile.tile.x && self->previous_tile.tile.y == self->current_tile.tile.y) {
            break;
        }
        if (owner->creature.target != 0) {
            /* BYTES: Comparing both coordinates keeps the word loads and high-half masks. */
            if (owner->creature.target_tile_x == self->current_tile.tile.x &&
                owner->creature.target_tile_y == self->current_tile.tile.y) {
                u16 height;
                motion->x.w.i = tile_center(owner->creature.target_tile_x);
                motion->y.w.i = tile_center(owner->creature.target_tile_y);
                motion->z.w.i = self->target_z;
                create_fading_trail_segment(motion, part);
                height = owner->creature.target->creature.ground_height; self->spell.phase++;
                particle_target_height->target_height = height;
                break;
            }
        }

        current_tile_x = self->current_tile.tile.x;
        current_tile_y = self->current_tile.tile.y;
        steps_left = --self->tiles_left;
        self->previous_tile.tile.x = current_tile_x;
        self->previous_tile.tile.y = current_tile_y;
        if (steps_left != 0) {
            s32 x = tile_center(self->current_tile.tile.x);
            s32 height = self->height.w.i;
            if (is_position_blocked_or_without_floor(x, tile_center(self->current_tile.tile.y), height) == 0) {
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
        motion->z.v += ((self->target_z << 16) - motion->z.v) >> 4;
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
