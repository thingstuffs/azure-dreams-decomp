#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/dir_step.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "engine/texture.h"
#include "slus.h"
#include "dungeon/actor.h"
#include "dungeon/level.h"
#include "dungeon/item.h"
#include "dungeon/monster/death.h"


struct ActorRecord;
struct ObjectPosition;
struct SpriteFrameState;
#include "dungeon/actor/lifecycle.h"

#include "shared/dungeon_floor.h"
#include "shared/gpu_packets.h"
#include "shared/actor_status_flags.h"
#include "dungeon/level/movement_limits.h"


/* Runs entity callbacks and updates motion, directional animation, and ground height. */
/* Runs Death state callbacks from death_slot_e_callbacks, updates sprite facing and height offsets, and resolves
 * ground contact. */
void run_entity_callbacks_and_update_ground(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite)
{
    ActorActionHandler update_callback;
    s32 state_compare;
    ActorRecord *entity_base = body;
    s16 old_state;
    s8 old_state_byte;
    s32 height_offset;
    s32 height_offset_2;
    u16 height_bits;
    s16 direction;
    s16 ground_height;
    s32 entity_flags;
    s32 height_work;
    u16 initial_flags;
    u16 sprite_flags;
    s32 height_accum;
    u16 motion_flags;

    if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
        void *entry_entity = body;
        ActorActionHandler entry_callback;

        entry_callback = body->action_callback.handler;
        if (entry_callback == death_slot_e_action_resume_address) {
            entry_callback(entry_entity, motion, sprite, entry_entity);
            return;
        }
        body->movement_queue_state &= PATH_LENGTH_MASK;
        return;
    }

    old_state_byte = body->pending_turn_updates;
    old_state = old_state_byte;
    if (refresh_actor_facing_and_lifecycle(body, motion, sprite, body) != 0) {
        return;
    }

    update_callback = body->action_callback.handler;

    if (update_callback != 0) {
        update_callback(body, motion, sprite, body);
    }
    death_slot_e_callbacks[body->action_id](body, motion, sprite, body);

    state_compare = old_state << 16;
    state_compare >>= 16;
    if (state_compare != body->pending_turn_updates) {
        try_move_actor_to_valid_position(body, motion, sprite, body);
        motion->x.v += motion->velocity_x.v;
        motion->y.v += motion->velocity_y.v;
    } else {
        motion->x.v += motion->velocity_x.v;
        motion->y.v += motion->velocity_y.v;
    }

    if (!(body->flags1C & ACTOR_HOVERING) &&
        !(body->action_state_flags & ACTION_NO_GRAVITY)) {
        motion->velocity_z.v += body->fall_ticks * FALL_SPEED_PER_TICK;
        body->fall_ticks++;
    } else {
        body->fall_ticks = 0;
    }
    body->height_offset.value += motion->velocity_z.v;
    initial_flags = sprite->flags;

    if (!(initial_flags & SPRITE_OFFSCREEN)) {
        u32 facing_flags;

        direction = VIEW_DIRECTION(entity_base->facing);
        if (body->sprite_direction != direction) {
            u8 *facing_frames = sprite->frameTable;
            select_indirect_table_entry(sprite,
                facing_frames[direction],
                sprite->frame_index);
            body->sprite_direction = direction;
        }

        if (dir_sprite_flag[direction] != 0) {
            facing_flags = sprite->flags | SPRITE_FLIP_X;
        } else {
            facing_flags = sprite->flags & ~SPRITE_FLIP_X;
        }
        sprite->flags = facing_flags;
        apply_monster_koyaw_data(entity_base->flags1C, &sprite->color);
        if (!(entity_base->flags1C & ACTOR_PARALYZED)) {
            if (!(sprite->flags & SPRITE_UPDATED_THIS_FRAME)) {
                advance_sprite_animation_and_textures(sprite);
            }
        } else {
            sprite->flags |= SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED;
            entity_base->flags1C &= ~ACTOR_HOVERING;
        }

        entity_base->flags1C &= ~ACTOR_GROUNDED;
        entity_flags = entity_base->flags1C;
        if (entity_flags & ACTOR_HOVERING) {
            sprite_flags = sprite->flags;
            if (!(sprite_flags & SPRITE_UPDATED_THIS_FRAME)) {
                u8 *frame_table = sprite->frameTable;

                if (frame_table == death_slot_e_direction_frames) {
                    if (sprite->frame_index == 3 && (sprite_flags & SPRITE_ANIM_STEPPED)) {
                        body->tail.scratch.death.velocity = 0x60000;
                        body->tail.scratch.death.acceleration = -0xD000;
                    }
                    body->action_data.height += body->tail.scratch.death.velocity;
                    body->tail.scratch.death.velocity += body->tail.scratch.death.acceleration;
                    if (body->action_data.height <= 0) {
                        body->action_data.height = 0;
                    }
                } else if (frame_table == death_slot_e_hurt_direction_frames || frame_table == death_slot_e_defeat_direction_frames) {
                    body->action_data.height -= 0x40000;
                    if (body->action_data.height <= 0) {
                        body->action_data.height = 0;
                    }
                } else if (frame_table != death_slot_e_leap_launch_direction_frames && frame_table != death_slot_e_leap_land_direction_frames &&
                           frame_table != death_slot_e_leap_recover_direction_frames) {
                    body->action_data.height = 0;
                }
            }

            height_work = body->action_state_flags & ACTION_NO_GRAVITY;
            if (height_work == 0) {
                height_offset = body->height_offset.parts.high;
                height_bits = body->height_offset.parts.high;
                if (height_work < height_offset) {
                    height_work = height_bits - 8;
                    body->height_offset.parts.high = height_work;
                } else {
                    height_work = height_offset < -8;
                    if (height_work != 0) {
                        height_work = height_bits + 8;
                        body->height_offset.parts.high = height_work;
                    }
                }
            }
        } else {
            height_work = body->action_data.height;
            height_accum = body->height_offset.value;
            motion_flags = body->action_state_flags;
            body->tail.scratch.death.unk_B8 = 0;
            body->action_data.height = 0;
            height_accum += height_work;
            body->height_offset.value = height_accum;
            height_offset = motion_flags & ACTION_NO_GRAVITY;
            if (height_offset == 0) {
                ground_height = sample_terrain_surface_height(motion->x.w.i, motion->y.w.i,
                                              entity_base->ground_height - HEIGHT_STEP) -
                            entity_base->ground_height;
                if (ground_height < body->height_offset.parts.high) {
                    body->height_offset.parts.high = ground_height;
                    body->fall_ticks = 0;
                    motion->velocity_z.v = 0;
                    entity_base->flags1C |= ACTOR_GROUNDED;
                }
            }
        }
    } else {
        if (initial_flags & SPRITE_ANIM_PAUSED) {
            sprite->flags = initial_flags & (~(SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED));
        } else {
            sprite->flags = initial_flags | (SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED);
        }
        entity_base->flags1C &= ~ACTOR_GROUNDED;
        entity_flags = entity_base->flags1C;

        if (!(entity_flags & ACTOR_HOVERING)) {
            height_work = body->action_data.height;
            height_accum = body->height_offset.value;
            motion_flags = body->action_state_flags;
            body->tail.scratch.death.unk_B8 = 0;
            body->action_data.height = 0;
            height_accum -= height_work;
            body->height_offset.value = height_accum;
            height_offset = motion_flags & ACTION_NO_GRAVITY;
            if (height_offset == 0) {
                ground_height = sample_terrain_surface_height(motion->x.w.i, motion->y.w.i,
                                              entity_base->ground_height - HEIGHT_STEP) -
                            entity_base->ground_height;
                if (ground_height < body->height_offset.parts.high) {
                    body->height_offset.parts.high = ground_height;
                    body->fall_ticks = 0;
                    motion->velocity_z.v = 0;
                    entity_base->flags1C |= ACTOR_GROUNDED;
                }
            }
        } else {
            if (!(sprite->flags & SPRITE_UPDATED_THIS_FRAME)) {
                u8 *frame_table = sprite->frameTable;

                if (frame_table == death_slot_e_direction_frames) {
                    body->tail.scratch.death.velocity = 0;
                    body->action_data.height = 0;
                } else if (frame_table == death_slot_e_hurt_direction_frames || frame_table == death_slot_e_defeat_direction_frames) {
                    body->action_data.height -= 0x40000;
                    if (body->action_data.height <= 0) {
                        body->action_data.height = 0;
                    }
                } else if (frame_table != death_slot_e_leap_launch_direction_frames && frame_table != death_slot_e_leap_land_direction_frames &&
                           frame_table != death_slot_e_leap_recover_direction_frames) {
                    body->action_data.height = 0;
                }
            }

            height_work = body->action_state_flags & ACTION_NO_GRAVITY;
            if (height_work == 0) {
                height_offset_2 = body->height_offset.parts.high;
                height_bits = body->height_offset.parts.high;
                if (height_work < height_offset_2) {
                    height_work = height_bits - 8;
                    body->height_offset.parts.high = height_work;
                } else {
                    height_work = height_offset_2 < -8;
                    if (height_work != 0) {
                        height_work = height_bits + 8;
                        body->height_offset.parts.high = height_work;
                    }
                }
            }
        }
    }
    entity_flags = entity_base->flags1C;
    if (entity_flags & ACTOR_REFRESH_GROUND) {
        entity_base->flags1C = entity_flags & ~ACTOR_REFRESH_GROUND;
        ground_height = sample_terrain_surface_height(tile_center(sprite->tile_x), tile_center(sprite->tile_y),
                              entity_base->ground_height - HEIGHT_STEP);
        if (ground_height < TERRAIN_NO_FLOOR) {
            body->height_offset.parts.high =
                body->height_offset.parts.high +
                (entity_base->ground_height - ground_height);
            entity_base->ground_height = ground_height;
        }
    }
    motion->z.w.i = entity_base->ground_height +
                             body->height_offset.parts.high -
                             body->action_data.halves.high;
    sprite->flags |= SPRITE_UPDATED_THIS_FRAME;
}
