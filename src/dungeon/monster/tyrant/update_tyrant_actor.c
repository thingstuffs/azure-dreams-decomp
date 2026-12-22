#include "shared/actor_property_flags.h"
#include "shared/sprite_frame_state.h"
#include "shared/actor_status_flags.h"
#include "dungeon/monster/tyrant/update_tyrant_actor.h"
#include "engine/entity.h"
#include "dungeon/item.h"

/* Updates entity callbacks, directional animation, movement, and ground contact. */
void update_tyrant_actor(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite)
{
    ActorActionHandler update_callback;
    ActorRecord *entity = body;
    s16 state_direction;
    s32 direction_index;
    void *call_entity;
    void *call_motion;
    void *call_part;
    void *call_self;
    s32 previous_state;
    s32 previous_state_2;
    ActorActionHandler callback;
    s32 view_angle;
    s32 ground_height;
    s16 base_height;
    s32 previous_direction;
    s32 entity_flags;
    s32 current_state;
    s32 wobble;
    s32 wobble_base;
    u16 part_flags;
    u16 new_part_flags;
    u8 direction_flag;

    if (g_dungeon_status.flags & 0x2000) {
        callback = body->unk_8C.handler;
        if (callback == &update_dungeon_actor_behavior) {
            call_self = body;
            callback(call_self, motion, sprite, call_self);
            return;
        }
        body->movement_queue_state &= 0x7F;
        return;
    }

    call_entity = body;
    call_motion = motion;
    call_part = sprite;
    previous_state_2 = ((u8)body->pending_turn_updates);
    call_self = body;
    state_direction = (s8)previous_state_2;
    if (refresh_actor_facing_and_lifecycle(call_entity, call_motion, call_part, call_self) != 0) {
        return;
    }

    update_callback = body->unk_8C.handler;
    if (update_callback != 0) {
        update_callback(body, motion, sprite, body);
    }
    tyrant_callbacks[body->action_id](body, motion, sprite, body);

    previous_state = (s32)state_direction << 16;
    current_state = body->pending_turn_updates;
    previous_state >>= 16;
    if (previous_state != current_state) {
        try_move_actor_to_valid_position(body, motion, sprite, body);
    }

    if (body->action_state_flags & 0x8000) {
        wobble = (unsigned short)body->tail.scratch.tyrant.wobble + 1;
        body->tail.scratch.tyrant.wobble = wobble;
        if (((s16)wobble >> 2) >= 2) {
            body->tail.scratch.tyrant.wobble = -8;
            play_sound_if_enabled(0x60B);
        }
        wobble = (unsigned short)body->tail.scratch.tyrant.wobble;
        wobble_base = (unsigned short)body->unk_A4.halves.high;
        wobble = (s16)wobble >> 2;
        if (wobble < 0) {
            wobble = -wobble;
        }
        wobble_base += wobble;
        sprite->clut = wobble_base;
    } else if ((body->flags14 & ACTOR_ELEMENT_MASK) != body->tail.scratch.tyrant.element) {
        update_owner_class_bits(body);
        body->tail.scratch.tyrant.element = body->flags14 & ACTOR_ELEMENT_MASK;
    }

    part_flags = sprite->flags;
    if (!(part_flags & SPRITE_OFFSCREEN)) {
        view_angle = g_game_work.view.camera_rotation.parts.viewAngle + entity->facing + 0x100;
        state_direction = (view_angle >> 9) & ACTOR_ELEMENT_MASK;
        previous_direction = body->sprite_direction;
        direction_index = (u16)state_direction;
        if (previous_direction != state_direction) {
            if (sprite->frameTable != 0) {
                u8 *facing_frames = sprite->frameTable;
                select_indirect_table_entry(sprite,
                              facing_frames[state_direction],
                              sprite->frame_index);
            }
            body->sprite_direction = state_direction;
        }

        direction_flag = dir_sprite_flag[direction_index];
        if (direction_flag != 0) {
            sprite->flags |= SPRITE_FLIP_X;
        } else {
            sprite->flags &= ~SPRITE_FLIP_X;
        }
        if (!(entity->flags1C & ACTOR_PARALYZED)) {
            if (!(sprite->flags & 0x40)) {
                advance_sprite_animation_and_textures(sprite);
            }
        } else {
            sprite->flags |= SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED;
        }
        apply_monster_koyaw_data(entity->flags1C, &sprite->color.c.r);
    } else {
        if (part_flags & SPRITE_ANIM_PAUSED) {
            new_part_flags = part_flags & (~(SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED));
        } else {
            new_part_flags = part_flags | (SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED);
        }
        sprite->flags = new_part_flags;
    }
    motion->x.v += motion->velocity_x.v;
    motion->y.v += motion->velocity_y.v;

    if (body->action_state_flags & 8) {
        body->fall_ticks = 0;
    } else {
        motion->velocity_z.v += (body->fall_ticks) * 0x14000;
        body->fall_ticks = body->fall_ticks + 1;
    }
    body->height_offset.value += motion->velocity_z.v;

    if (!(body->action_state_flags & 4)) {
        ground_height = sample_terrain_surface_height((u16)motion->x.w.i,
                               (u16)motion->y.w.i,
                               entity->ground_height - 0x20);
        if ((s16)ground_height < 0x200) {
            base_height = entity->ground_height;
            if (body->height_offset.parts.high + base_height < (s16)ground_height) {
                entity->flags1C &= ACTOR_GROUNDED_CLEAR_MASK;
            } else {
                if ((s16)ground_height >= base_height) {
                    body->height_offset.value = 0;
                    motion->velocity_z.v = 0;
                    entity->flags1C |= ACTOR_GROUNDED;
                    body->fall_ticks = 0;
                } else {
                    motion->velocity_z.v = 0;
                    entity->flags1C |= ACTOR_GROUNDED;
                    body->fall_ticks = 0;
                    body->height_offset.parts.high = ground_height - entity->ground_height;
                }
            }
            entity_flags = entity->flags1C;
            if (entity_flags & ACTOR_REFRESH_GROUND) {
                entity->flags1C = entity_flags & ACTOR_REFRESH_GROUND_CLEAR_MASK;
                ground_height = sample_terrain_surface_height(
                    (sprite->tile_x << 6) | 0x20,
                    (sprite->tile_y << 6) | 0x20,
                    entity->ground_height - 0x20);
                body->height_offset.parts.high +=
                    entity->ground_height - ground_height;
                entity->ground_height = ground_height;
            }
        } else {
            entity->flags1C &= ACTOR_GROUNDED_CLEAR_MASK;
        }
    } else {
        entity->flags1C &= ACTOR_GROUNDED_CLEAR_MASK;
    }

    motion->z.w.i =
        entity->ground_height + body->height_offset.parts.high;
    sprite->flags |= 0x40;

    return;
}
