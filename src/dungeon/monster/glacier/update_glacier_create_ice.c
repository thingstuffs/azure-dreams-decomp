#include "engine/graphics/sprite_animation.h"
#include "shared/object_node.h"
#include "shared/dungeon_height_query.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/dungeon_sprite_data.h"
#include "shared/slus_callbacks.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "shared/dungeon_moving_views.h"
#include "dungeon/level.h"
#include "engine/node.h"
#include "dungeon/player/object.h"
#include "dungeon/spell/casting_and_effect_loading.h"
#include "engine/scene.h"
#include "engine/graphics.h"
#include "dungeon/system.h"
#include "sdk/libc.h"
#include "dungeon/data.h"

#include "dungeon/monster/glacier.h"

#include "dungeon/monster/glacier_frames.h"
#include "shared/actor_action_flags.h"
#include "dungeon/level/movement_limits.h"
#include "dungeon/effect.h"

/* ActorRecord.action_phase of the action with which Glacier creates a block of ice. */
enum GlacierIcePhase {
    GLACIER_ICE_BEGIN = 0, /* play the sound and set the ticks; off screen go to CREATE */
    GLACIER_ICE_BLOW = 1, /* blow cold particles */
    GLACIER_ICE_CREATE = 2, /* create the ice if it can stand on the tile ahead */
    GLACIER_ICE_TURN_AWAY = 3, /* turn half around */
    GLACIER_ICE_PAUSE = 4, /* wait ten ticks; off screen go on at once */
    GLACIER_ICE_PLAY = 5, /* play the frames */
    GLACIER_ICE_HOLD = 6, /* wait twenty ticks; off screen go on at once */
    GLACIER_ICE_TURN_BACK = 7, /* turn half around again */
    GLACIER_ICE_WAIT_ICE = 8, /* wait for the mark that the ice sets in scratch.glacier.mode */
    GLACIER_ICE_END = 9, /* spend MP, give control back */
    GLACIER_ICE_NO_ROOM = 0x10, /* the ice cannot stand on the tile ahead: wait thirty ticks, then end */
};

static __inline__ void update_glacier_half_turn(ActorRecord *actor, ActorRecord *entity) {
    s32 spin_angle;

    actor->action_timer++;
    if ((actor->action_timer & 3) == 0) {
        spin_angle = entity->creature.facing;
        spin_angle += ANGLE_STEP;
        if (spin_angle >= ANGLE_FULL_TURN) {
            spin_angle -= ANGLE_FULL_TURN;
        }
        entity->creature.facing = spin_angle;
    }
    if (actor->action_timer != 19) {
        return;
    }
    actor->action_timer = 0;
    actor->action_phase++;
}

/* Glacier makes ice on the tile ahead that slides on and can push an actor along; meanwhile Glacier turns half
 * around twice, and spends MP after the ice is gone. A blocked tile means no ice or turning, but MP is still spent. */
void update_glacier_create_ice(ActorRecord *actor, ObjectPosition *motion, SpriteFrameState *animation,
                               ActorRecord *entity) {
    SVECTOR offsets;
    u16 collision_flags;
    s16 floor_height;
    s32 particle_index;
    s32 x;
    s32 y;
    ObjectNodeHeader *particle;
    CollidingSpriteParticleBody *particle_work;
    SpriteFrameState *sprite;
    ObjectPosition *particle_transform;
    SpriteFrameState *actor_sprite;
    ActorDirectionStep *directions;

    switch (actor->action_phase) {
    case GLACIER_ICE_BEGIN:
        if (animation->flags & SPRITE_OFFSCREEN) {
            actor->action_phase = GLACIER_ICE_CREATE;
            animation->flags |= SPRITE_ANIM_DONE;
            return;
        }
        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        actor->action_timer = 14;
        actor->tail.scratch.glacier.ice_status = GLACIER_ICE_PENDING;
        actor->tail.scratch.glacier.ice_tile_blocked = 0;
        actor->action_phase++;
        play_sound_if_enabled(AUDIO_ICE_OR_TELEPORT);
        return;

    case GLACIER_ICE_BLOW:
        for (particle_index = 0; particle_index < 2; particle_index++) {
            particle = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
            if (particle != NULL) {

                particle_work = NODE_BODY(particle);
                particle_work->remaining = 0x28;
                particle->update_callback = grow_terrain_colliding_sprite;
                register_node(particle, project_sprite_chain);

                sprite = particle->sprite;
                sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                sprite->tpage_abr = BLEND_ADD_QUARTER;
                sprite->flags |= SPRITE_FLIP_Y;

                actor_sprite = NODE_HEADER(actor)->sprite;
                particle_transform = particle->position;
                if (get_sprite_attachment_offset(actor_sprite->source, actor_sprite, &offsets,
                                                 GLACIER_BREATH_ATTACHMENT)) {
                    particle_transform->x.w.i = motion->x.w.i;
                    particle_transform->y.w.i = motion->y.w.i;
                    particle_transform->z.w.i = motion->z.w.i;
                    particle_transform->x.w.i += offsets.vx;
                    particle_transform->y.w.i += offsets.vy;
                    particle_transform->z.w.i += offsets.vz;
                }

                x = (rand() & 0x1F) - 0x10;
                y = (rand() & 0x1F) - 0x10;
                particle_transform->x.w.i += x;
                particle_transform->y.w.i += y;
                particle_work->velocity_x = x << 12;
                particle_work->velocity_y = y << 12;
                particle_work->velocity_x += glacier_direction_offsets[FACING_DIRECTION(entity->creature.facing)].x
                                             << 16;
                particle_work->velocity_y += glacier_direction_offsets[FACING_DIRECTION(entity->creature.facing)].y
                                             << 16;
                particle_work->velocity_z = -(rand() + 0x50000);
                particle_work->acceleration_z = 0x6000;

                sprite = particle->sprite;
                sprite->scale_x = ONE / 2;
                sprite->scale_y = ONE / 2;
                sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
                sprite->clut = CLUT_ID(DUNGEON_EFFECT_CLUT_X, DUNGEON_EFFECT_CLUT_Y);
                sprite->flags |= SPRITE_OWN_CLUT;
                select_sprite_source_entry(sprite, effect_sprite_sources, EFFECT_SPRITE_DEFAULT);
            }
        }

        actor->action_timer--;
        if (actor->action_timer > 0 && !(animation->flags & SPRITE_OFFSCREEN)) {
            return;
        }
        actor->action_timer = 120;
        actor->action_phase++;
        return;

    case GLACIER_ICE_CREATE:
        if ((animation->frame_index == 2 &&
             (animation->flags & SPRITE_ANIM_STEPPED)) ||
            (animation->flags & SPRITE_OFFSCREEN)) {
            animation->flags |= SPRITE_ANIM_PAUSED;
            actor->action_timer = 35;
        }

        actor->action_timer--;
        if (actor->action_timer <= 0 || (animation->flags & SPRITE_OFFSCREEN)) {
            actor->action_timer = 0;
            animation->flags &= ~SPRITE_ANIM_PAUSED;
        }

        if (actor->action_timer == 10 || (animation->flags & SPRITE_OFFSCREEN)) {
            directions = glacier_direction_offsets;
            actor->tail.scratch.glacier.ice_tile_blocked = 0;
            x = motion->x.w.i +
                (directions[FACING_DIRECTION(entity->creature.facing)].x << TILE_SHIFT);
            y = motion->y.w.i +
                (directions[FACING_DIRECTION(entity->creature.facing)].y << TILE_SHIFT);

            if (is_position_blocked_or_without_floor(x, y,
                                                     motion->z.w.i) != 0) {
                actor->tail.scratch.glacier.ice_tile_blocked = 1;
            }
            if (actor->tail.scratch.glacier.ice_tile_blocked == 0) {
                get_offset_map_cell_value_and_flags(animation->tile_x,
                                                    animation->tile_y,
                                                    FACING_DIRECTION(entity->creature.facing),
                                                    &collision_flags);
                if (collision_flags & (TILE_BLOCKED | TILE_HOVER_ONLY)) {
                    actor->tail.scratch.glacier.ice_tile_blocked = 1;
                }
            }
            if (actor->tail.scratch.glacier.ice_tile_blocked == 0) {
                if (find_wall_or_rock_on_tile(entity,
                                              animation->tile_x +
                                                  directions[FACING_DIRECTION(entity->creature.facing)].x,
                                              animation->tile_y +
                                                  directions[FACING_DIRECTION(entity->creature.facing)].y,
                                              motion->z.w.i) != NULL) {
                    actor->tail.scratch.glacier.ice_tile_blocked = 1;
                }
            }
            if (actor->tail.scratch.glacier.ice_tile_blocked == 0) {
                floor_height = sample_terrain_surface_height(x, y,
                                                             motion->z.w.i - HEIGHT_STEP);
                if (floor_height >= TERRAIN_NO_FLOOR ||
                    floor_height > motion->z.w.i + HEIGHT_STEP ||
                    floor_height < motion->z.w.i - HEIGHT_STEP) {
                    actor->tail.scratch.glacier.ice_tile_blocked = 1;
                }
            }
            if (actor->tail.scratch.glacier.ice_tile_blocked == 0) {
                create_glacier_ice(actor, motion, animation);
            }
        }
        if (!(animation->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        set_record_integer_tile_center(motion, animation->tile_x, animation->tile_y);

        if (animation->frameTable != glacier_direction_frames) {
            u8 *facing_frames;

            animation->frameTable = glacier_direction_frames;
            animation->flags &= ~SPRITE_ANIM_PAUSED;
            facing_frames = animation->frameTable;
            select_sprite_entry(animation,
                                facing_frames
                                    [VIEW_DIRECTION(entity->creature.facing)],
                                0);
        }
        actor->action_timer = 0;
        if (actor->tail.scratch.glacier.ice_tile_blocked == 0) {
            actor->action_phase++;
            return;
        }
        actor->action_phase = GLACIER_ICE_NO_ROOM;
        return;

    case GLACIER_ICE_TURN_AWAY:
        update_glacier_half_turn(actor, entity);
        return;

    case GLACIER_ICE_PAUSE:
        actor->action_timer++;
        if (actor->action_timer < 10 && !(animation->flags & SPRITE_OFFSCREEN)) {
            return;
        }
        actor->action_timer = 0;
        actor->action_phase++;
        SELECT_VIEW_FRAMES(animation, glacier_alt_direction_frames, entity->creature.facing);
        return;

    case GLACIER_ICE_PLAY:
        if (animation->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            SELECT_VIEW_FRAMES(animation, glacier_direction_frames, entity->creature.facing);
            actor->action_timer = 0;
            actor->action_phase++;
        }
        return;

    case GLACIER_ICE_HOLD:
        actor->action_timer++;
        if (actor->action_timer < 20 && !(animation->flags & SPRITE_OFFSCREEN)) {
            return;
        }
        actor->action_timer = 0;
        actor->action_phase++;
        return;

    case GLACIER_ICE_TURN_BACK:
        update_glacier_half_turn(actor, entity);
        return;

    case GLACIER_ICE_WAIT_ICE:
        if ((s8)actor->tail.scratch.glacier.ice_status != GLACIER_ICE_REMOVED) {
            return;
        }
        actor->action_timer = 0;
        actor->action_phase++;
        return;

    case GLACIER_ICE_END:
        spend_actor_mp(entity, MP_POINTS(8));
        actor->action_callback.handler = update_glacier_turn;
        g_dungeon_status.active_actor = NULL;
        entity->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;

    /* fallthrough */
    case GLACIER_ICE_NO_ROOM:
        actor->action_timer++;
        if (actor->action_timer >= 30) {
            actor->action_phase = GLACIER_ICE_END;
            actor->action_timer = 0;
        }
        return;

    default:
        break;
    }
}
