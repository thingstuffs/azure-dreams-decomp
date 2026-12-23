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
#include "dungeon/actor/spell_resource_ids_g01008.h"
#include "engine/scene.h"
#include "engine/graphics.h"
#include "dungeon/system.h"
#include "sdk/libc.h"
#include "dungeon/data.h"





#include "dungeon/monster/glacier.h"

#include "dungeon/monster/glacier_frames.h"
#include "shared/actor_action_flags.h"
#include "dungeon/level/movement_limits.h"



/* Glacier makes ice on the tile ahead, which slides on and pushes an actor along, then spins and spends MP. If the
 * tile is blocked there is no ice and no spin, but the MP is spent. */
void update_glacier_create_ice(ActorRecord *actor, ObjectPosition *motion, SpriteFrameState *animation, ActorRecord *entity) {
    GteOffset offsets;
    u16 collision_flags;
    s16 floor_height;
    s32 particle_index;
    s32 x;
    s32 y;
    s32 target_x;
    s32 target_y;
    ObjectNodeHeader *particle;
    CollidingSpriteParticleBody *particle_work;
    SpriteFrameState *sprite;
    ObjectPosition *particle_transform;
    SpriteFrameState *owner;
    ActorDirectionStep *directions;
    s32 spin_angle;

#define motion motion

    switch (actor->action_phase) {
    case 0:
        if (animation->flags & SPRITE_OFFSCREEN) {
            actor->action_phase = 2;
            animation->flags |= SPRITE_ANIM_DONE;
            return;
        }
        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        actor->action_timer = 0xE;
        actor->tail.scratch.glacier.mode = 0;
        actor->tail.scratch.glacier.action_marker = 0;
        actor->action_phase++;
        play_sound_if_enabled(0x80A);
        return;

    case 1:
        for (particle_index = 0; particle_index < 2; particle_index++) {
            particle = allocate_flagged_object_node(0x212);
            if (particle != 0) {

                particle_work = NODE_BODY(particle);
                particle_work->remaining = 0x28;
                particle->update_callback = grow_terrain_colliding_sprite;
                register_node(particle, project_sprite_chain);

                sprite = particle->sprite;
                sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                sprite->tpage_abr = BLEND_ADD_QUARTER;
                sprite->flags |= SPRITE_FLIP_Y;

                owner = NODE_HEADER(actor)->sprite;
                particle_transform = particle->position;
                if (resolve_record_orientation_or_fallback(owner->source, owner, &offsets.orientation, 1)) {
                    particle_transform->x.w.i = motion->x.w.i;
                    particle_transform->y.w.i = motion->y.w.i;
                    particle_transform->z.w.i = motion->z.w.i;
                    particle_transform->x.w.i += offsets.distance[0];
                    particle_transform->y.w.i += offsets.distance[1];
                    particle_transform->z.w.i += offsets.distance[2];
                }

                x = (rand() & 0x1F) - 0x10;
                y = (rand() & 0x1F) - 0x10;
                particle_transform->x.w.i += x;
                particle_transform->y.w.i += y;
                particle_work->velocity_x = x << 12;
                particle_work->velocity_y = y << 12;
                particle_work->velocity_x += glacier_direction_offsets[FACING_DIRECTION(entity->facing)].x << 16;
                particle_work->velocity_y += glacier_direction_offsets[FACING_DIRECTION(entity->facing)].y << 16;
                particle_work->velocity_z = -(rand() + 0x50000);
                particle_work->acceleration_z = 0x6000;

                sprite = particle->sprite;
                sprite->scale_x = ONE / 2;
                sprite->scale_y = ONE / 2;
                sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
                sprite->clut = 0x7DCF;
                sprite->flags |= SPRITE_OWN_CLUT;
                select_record_entry_and_value(sprite, effect_sprite_sources, 0);
            }
        }

        actor->action_timer--;
        if (actor->action_timer > 0 && !(animation->flags & SPRITE_OFFSCREEN)) {
            return;
        }
        actor->action_timer = 0x78;
        actor->action_phase++;
        return;

    case 2:
        if ((animation->frame_index == 2 &&
             (animation->flags & SPRITE_ANIM_STEPPED)) ||
            (animation->flags & SPRITE_OFFSCREEN)) {
            animation->flags |= SPRITE_ANIM_PAUSED;
            actor->action_timer = 0x23;
        }

        actor->action_timer--;
        if (actor->action_timer <= 0 || (animation->flags & SPRITE_OFFSCREEN)) {
            actor->action_timer = 0;
            animation->flags &= ~SPRITE_ANIM_PAUSED;
        }

        if (!(actor->action_timer != 0x0A && !(animation->flags & SPRITE_OFFSCREEN))) {
            directions = glacier_direction_offsets;
            actor->tail.scratch.glacier.action_marker = 0;
            x = motion->x.w.i +
                (directions[FACING_DIRECTION(entity->facing)].x << 6);
            y = motion->y.w.i +
                (directions[FACING_DIRECTION(entity->facing)].y << 6);
            target_x = x;
            target_y = y;

            if (check_left_tile_and_center_height(target_x, target_y,
                                   motion->z.w.i) != 0) {
                actor->tail.scratch.glacier.action_marker = 1;
            }
            if (actor->tail.scratch.glacier.action_marker == 0) {
                get_offset_map_cell_value_and_flags(animation->tile_x,
                              animation->tile_y,
                              FACING_DIRECTION(entity->facing),
                              &collision_flags);
                if (collision_flags & (TILE_BLOCKED | TILE_HOVER_ONLY)) {
                    actor->tail.scratch.glacier.action_marker = 1;
                }
            }
            if (actor->tail.scratch.glacier.action_marker == 0) {
                if (find_species_actor_on_tile(entity,
                        animation->tile_x +
                            directions[FACING_DIRECTION(entity->facing)].x,
                        animation->tile_y +
                            directions[FACING_DIRECTION(entity->facing)].y,
                        motion->z.w.i) != 0) {
                    actor->tail.scratch.glacier.action_marker = 1;
                }
            }
            if (actor->tail.scratch.glacier.action_marker == 0) {
                floor_height = sample_terrain_surface_height(target_x, target_y,
                                     motion->z.w.i - 0x20);
                if (floor_height >= TERRAIN_NO_FLOOR ||
                    floor_height > motion->z.w.i + 0x20 ||
                    floor_height < motion->z.w.i - 0x20) {
                    actor->tail.scratch.glacier.action_marker = 1;
                }
            }
            if (actor->tail.scratch.glacier.action_marker == 0) {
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
                    [VIEW_DIRECTION(entity->facing)],
                0);
        }
        actor->action_timer = 0;
        if (actor->tail.scratch.glacier.action_marker == 0) {
            actor->action_phase++;
            return;
        }
        actor->action_phase = 0x10;
        return;

    case 3:
        actor->action_timer++;
        if ((actor->action_timer & 3) == 0) {

            spin_angle = entity->facing;
            spin_angle += ANGLE_STEP;

            if (spin_angle >= ANGLE_FULL_TURN) {
                spin_angle -= ANGLE_FULL_TURN;
            }
            entity->facing = spin_angle;
        }
        if (actor->action_timer != 0x13) {
            return;
        }
        actor->action_timer = 0;
        actor->action_phase++;
        return;

    case 4:
        actor->action_timer++;
        if (actor->action_timer < 0x0A && !(animation->flags & SPRITE_OFFSCREEN)) {
            return;
        }
        actor->action_timer = 0;
        actor->action_phase++;
        animation->frameTable = glacier_frame_set_1;
        select_sprite_entry(animation,
            glacier_frame_set_1[VIEW_DIRECTION(entity->facing)],
            0);
        return;

    case 5:
        if (animation->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            animation->frameTable = glacier_direction_frames;
            select_sprite_entry(animation,
                glacier_direction_frames[VIEW_DIRECTION(entity->facing)],
                0);
            actor->action_timer = 0;
            actor->action_phase++;
        }
        return;

    case 6:
        actor->action_timer++;
        if (actor->action_timer < 0x14 && !(animation->flags & SPRITE_OFFSCREEN)) {
            return;
        }
        actor->action_timer = 0;
        actor->action_phase++;
        return;

    case 7:
        actor->action_timer++;
        if ((actor->action_timer & 3) == 0) {

            spin_angle = entity->facing;
            spin_angle += ANGLE_STEP;

            if (spin_angle >= ANGLE_FULL_TURN) {
                spin_angle -= ANGLE_FULL_TURN;
            }
            entity->facing = spin_angle;
        }
        if (actor->action_timer != 0x13) {
            return;
        }
        actor->action_timer = 0;
        actor->action_phase++;
        return;

    case 8:
        if ((s8)actor->tail.scratch.glacier.mode != 0x4D) {
            return;
        }
        actor->action_timer = 0;
        actor->action_phase++;
        return;

    case 9:
        spend_actor_mp(entity, MP_POINTS(8));
        actor->action_callback.handler = update_glacier_actor_behavior;
        g_dungeon_status.active_actor = 0;
        entity->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;

    /* fallthrough */
    case 16:
        actor->action_timer++;
        if (actor->action_timer >= 0x1E) {
            actor->action_phase = 9;
            actor->action_timer = 0;
        }
        return;

    default:
        break;
    }

}
