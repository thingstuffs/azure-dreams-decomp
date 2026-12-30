#include "shared/actor_property_flags.h"
#include "shared/sprite_frame_state.h"
#include "shared/actor_status_flags.h"
#include "dungeon/level/movement_limits.h"
#include "dungeon/monster/tyrant/update_tyrant_actor.h"
#include "engine/entity.h"
#include "dungeon/item.h"
#include "dungeon/monster/tyrant/actions.h"
#include "shared/audio_commands.h"

/* Updates entity callbacks, directional animation, movement, and ground contact. */
void update_tyrant_motion_and_facing(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite) {
    ActorActionHandler update_callback;
    ActorRecord *entity = body;
    s16 saved_turn_updates;
    s16 view_direction;
    s32 direction_index;
    void *call_entity;
    void *call_motion;
    SpriteFrameState *call_sprite;
    void *call_self;
    s32 previous_turn_updates;
    s8 turn_updates;
    ActorActionHandler callback;
    s32 biased_view_facing;
    s16 ground_height;
    s16 base_height;
    s32 previous_direction;
    s32 entity_flags;
    s32 current_turn_updates;
    s32 wobble;
    s32 wobble_clut;
    u16 sprite_flags;
    u16 new_sprite_flags;

    if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
        callback = body->action_callback.handler;
        if (callback == &update_tyrant_turn) {
            call_self = body;
            callback(call_self, position, sprite, call_self);
            return;
        }
        body->creature.movement_queue_state &= PATH_LENGTH_MASK;
        return;
    }

    call_entity = body;
    call_motion = position;
    call_sprite = sprite;
    turn_updates = body->creature.pending_turn_updates;
    call_self = body;
    saved_turn_updates = turn_updates;
    if (refresh_actor_facing_and_lifecycle(call_entity, call_motion, call_sprite, call_self) != 0) {
        return;
    }

    update_callback = body->action_callback.handler;
    if (update_callback != NULL) {
        update_callback(body, position, sprite, body);
    }
    tyrant_callbacks[body->action_id](body, position, sprite, body);

    previous_turn_updates = saved_turn_updates << 16;
    current_turn_updates = body->creature.pending_turn_updates;
    previous_turn_updates >>= 16;
    if (previous_turn_updates != current_turn_updates) {
        try_move_actor_to_valid_position(body, position, sprite, body);
    }

    if (body->action_state_flags & TYRANT_WILD) {
        body->tail.scratch.tyrant.wobble++;
        if ((body->tail.scratch.tyrant.wobble >> 2) >= 2) {
            body->tail.scratch.tyrant.wobble = -8;
            play_sound_if_enabled(AUDIO_TYRANT_WOBBLE);
        }
        wobble = (unsigned short)body->tail.scratch.tyrant.wobble;
        wobble_clut = (unsigned short)body->action_data.halves.high;
        wobble = (s16)wobble >> 2;
        if (wobble < 0) {
            wobble = -wobble;
        }
        wobble_clut += wobble;
        sprite->clut = wobble_clut;
    } else if ((body->creature.property_flags & ACTOR_ELEMENT_MASK) != body->tail.scratch.tyrant.element) {
        set_monster_sprite_clut_by_class(body);
        body->tail.scratch.tyrant.element = body->creature.property_flags & ACTOR_ELEMENT_MASK;
    }

    sprite_flags = sprite->flags;
    if (!(sprite_flags & SPRITE_OFFSCREEN)) {
        biased_view_facing =
            g_game_work.view.camera_rotation.parts.viewAngle + entity->creature.facing + ANGLE_STEP / 2;
        view_direction = (biased_view_facing >> DIRECTION_SHIFT) & DIRECTION_MASK;
        previous_direction = body->sprite_direction;
        direction_index = (u16)view_direction;
        if (previous_direction != view_direction) {
            if (sprite->frameTable != NULL) {
                u8 *facing_frames = sprite->frameTable;
                set_sprite_group_frame(sprite,
                                       facing_frames[view_direction],
                                       sprite->frame_index);
            }
            body->sprite_direction = view_direction;
        }

        if (dir_sprite_flag[direction_index] != 0) {
            sprite->flags |= SPRITE_FLIP_X;
        } else {
            sprite->flags &= ~SPRITE_FLIP_X;
        }
        if (!(entity->creature.state_flags & ACTOR_PARALYZED)) {
            if (!(sprite->flags & SPRITE_UPDATED_THIS_FRAME)) {
                advance_sprite_animation_and_textures(sprite);
            }
        } else {
            sprite->flags |= SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED;
        }
        apply_actor_status_tint(entity->creature.state_flags, &sprite->color);
    } else {
        if (sprite_flags & SPRITE_ANIM_PAUSED) {
            new_sprite_flags = sprite_flags & (~(SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED));
        } else {
            new_sprite_flags = sprite_flags | (SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED);
        }
        sprite->flags = new_sprite_flags;
    }
    position->x.v += position->velocity_x.v;
    position->y.v += position->velocity_y.v;

    if (body->action_state_flags & ACTION_NO_GRAVITY) {
        body->fall_ticks = 0;
    } else {
        position->velocity_z.v += body->fall_ticks * FALL_SPEED_PER_TICK;
        body->fall_ticks++;
    }
    body->height_offset.value += position->velocity_z.v;

    if (!(body->action_state_flags & ACTION_NO_LANDING)) {
        ground_height = sample_terrain_surface_height(position->x.w.i, position->y.w.i,
                                                      entity->creature.ground_height - HEIGHT_STEP);
        if (ground_height < TERRAIN_NO_FLOOR) {
            base_height = entity->creature.ground_height;
            if (body->height_offset.parts.high + base_height < ground_height) {
                entity->creature.state_flags &= ~ACTOR_GROUNDED;
            } else {
                if (ground_height >= base_height) {
                    body->height_offset.value = 0;
                    position->velocity_z.v = 0;
                    entity->creature.state_flags |= ACTOR_GROUNDED;
                    body->fall_ticks = 0;
                } else {
                    position->velocity_z.v = 0;
                    entity->creature.state_flags |= ACTOR_GROUNDED;
                    body->fall_ticks = 0;
                    body->height_offset.parts.high = ground_height - entity->creature.ground_height;
                }
            }
            entity_flags = entity->creature.state_flags;
            if (entity_flags & ACTOR_REFRESH_GROUND) {
                entity->creature.state_flags = entity_flags & ~ACTOR_REFRESH_GROUND;
                ground_height = sample_terrain_surface_height(tile_center(sprite->tile_x),
                                                              tile_center(sprite->tile_y),
                                                              entity->creature.ground_height - HEIGHT_STEP);
                body->height_offset.parts.high +=
                    entity->creature.ground_height - ground_height;
                entity->creature.ground_height = ground_height;
            }
        } else {
            entity->creature.state_flags &= ~ACTOR_GROUNDED;
        }
    } else {
        entity->creature.state_flags &= ~ACTOR_GROUNDED;
    }

    position->z.w.i =
        entity->creature.ground_height + body->height_offset.parts.high;
    sprite->flags |= SPRITE_UPDATED_THIS_FRAME;
}
