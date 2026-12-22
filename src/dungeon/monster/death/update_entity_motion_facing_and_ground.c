#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/dir_step.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "records/Rec_D_80082E80.h"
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

/* Run entity callbacks and update motion, facing, and ground height. */
/* Runs Death state callbacks from death_slot_d_callbacks, updates sprite facing and height offsets, and resolves
 * ground contact. */
void update_entity_motion_facing_and_ground(ActorRecord *entity, ObjectPosition *motion, SpriteFrameState *sprite)
{
    ActorActionHandler update_callback;
    ActorRecord *entity_base = entity;
    s16 old_state;
    ActorRecord *call_entity;
    ObjectPosition *call_motion;
    SpriteFrameState *call_sprite;
    s32 height_offset;
    s16 direction;
    s16 ground_height;
    s32 flags;
    s32 height_step;
    s32 state_check;
    s32 state_check_2;
    u16 initial_flags;
    u16 sprite_flags;

    if (g_dungeon_status.flags & 0x2000) {
        ActorRecord *entry_entity = entity;
        ActorActionHandler entry_callback;

        entry_callback = entity->unk_8C.handler;
        if (entry_callback == death_slot_d_action_resume_address) {
            entry_callback(entry_entity, motion, sprite, entry_entity);
            return;
        }
        entity->movement_queue_state &= 0x7F;
        return;
    }

    call_entity = entity;
    call_motion = motion;
    call_sprite = sprite;
    old_state = entity->pending_turn_updates;
    if (refresh_actor_facing_and_lifecycle(call_entity, call_motion, call_sprite, entity) != 0) {
        return;
    }

    update_callback = entity->unk_8C.handler;

    if (update_callback != 0) {
        update_callback(entity, motion, sprite, entity);
    }
    death_slot_d_callbacks[entity->action_id](entity, motion, sprite, entity);
    state_check = (u32)(u16)old_state << 16;
    state_check >>= 16;
    if (state_check != entity->pending_turn_updates) {
        try_move_actor_to_valid_position(entity, motion, sprite, entity);
        motion->x.v += motion->velocity_x.v;
        motion->y.v += motion->velocity_y.v;
    } else {
        motion->x.v += motion->velocity_x.v;
        motion->y.v += motion->velocity_y.v;
    }

    if (!(entity->flags1C & 0x40000) &&
        !(entity->action_state_flags & 8)) {
        motion->velocity_z.v += entity->fall_ticks * 0x14000;
        entity->fall_ticks++;
    } else {
        entity->fall_ticks = 0;
    }
    entity->height_offset.value += motion->velocity_z.v;
    initial_flags = sprite->flags;

    if (!(initial_flags & SPRITE_OFFSCREEN)) {
        direction = VIEW_DIRECTION(entity_base->facing);
        if (entity->sprite_direction != direction) {
            u8 *facing_frames = sprite->frameTable;
            select_indirect_table_entry(sprite,
                facing_frames[direction],
                sprite->frame_index);
            entity->sprite_direction = direction;
        }
        if (dir_sprite_flag[direction] != 0) {
            sprite->flags |= SPRITE_FLIP_X;
        } else {
            sprite->flags &= ~SPRITE_FLIP_X;
        }
        apply_monster_koyaw_data(entity_base->flags1C, &sprite->color.c.r);
        if (!(entity_base->flags1C & ACTOR_PARALYZED)) {
            if (!(sprite->flags & 0x40)) {
                advance_sprite_animation_and_textures(sprite);
            }
        } else {
            sprite->flags |= SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED;
            entity_base->flags1C &= 0xFFFBFFFF;
        }

        entity_base->flags1C &= ACTOR_GROUNDED_CLEAR_MASK;
        flags = entity_base->flags1C;
        if (flags & 0x40000) {
            sprite_flags = sprite->flags;
            if (!(sprite_flags & 0x40)) {
                u8 *direction_frames = sprite->frameTable;

                if (direction_frames == death_slot_d_direction_frames) {
                    if (sprite->frame_index == 3 && (sprite_flags & SPRITE_ANIM_STEPPED)) {
                        entity->tail.scratch.death.velocity = 0x60000;
                        entity->tail.scratch.death.acceleration = -0xD000;
                    }
                    entity->unk_A4.value += entity->tail.scratch.death.velocity;
                    entity->tail.scratch.death.velocity += entity->tail.scratch.death.acceleration;
                    if (entity->unk_A4.value <= 0) {
                        entity->unk_A4.value = 0;
                    }
                } else if (direction_frames == death_slot_d_hurt_direction_frames || direction_frames == death_slot_d_defeat_direction_frames) {
                    entity->unk_A4.value -= 0x40000;
                    if (entity->unk_A4.value <= 0) {
                        entity->unk_A4.value = 0;
                    }
                } else if (direction_frames != death_slot_d_leap_launch_direction_frames && direction_frames != death_slot_d_leap_land_direction_frames &&
                           direction_frames != death_slot_d_leap_recover_direction_frames) {
                    entity->unk_A4.value = 0;
                }
            }

            height_step = entity->action_state_flags & 8;
            if (height_step == 0) {
                flags = (u16)entity->height_offset.parts.high;
                height_offset = entity->height_offset.parts.high;
                if (height_step >= height_offset) {
                    height_step = height_offset < -8;
                    if (height_step != 0) {
                        height_step = flags + 8;
                        entity->height_offset.parts.high = height_step;
                    }
                } else {
                    height_step = flags - 8;
                    entity->height_offset.parts.high = height_step;
                }
            }
        } else {
            state_check_2 = entity->unk_A4.value;
            entity->tail.scratch.death.unk_B8 = 0;
            entity->unk_A4.value = 0;
            entity->height_offset.value += state_check_2;
            if (!(entity->action_state_flags & 8)) {
                ground_height = sample_terrain_surface_height(((u16)motion->x.w.i),
                                              ((u16)motion->y.w.i),
                                              entity_base->ground_height - 0x20) -
                                entity_base->ground_height;
                if (ground_height < entity->height_offset.parts.high) {
                    entity->height_offset.parts.high = ground_height;
                    entity->fall_ticks = 0;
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
        entity_base->flags1C &= ACTOR_GROUNDED_CLEAR_MASK;
        flags = entity_base->flags1C;

        if (!(flags & 0x40000)) {
            s32 landing_step;

            landing_step = entity->unk_A4.value;
            entity->tail.scratch.death.unk_B8 = 0;
            entity->unk_A4.value = 0;
            entity->height_offset.value -= landing_step;
            if (!(entity->action_state_flags & 8)) {
                ground_height = sample_terrain_surface_height(((u16)motion->x.w.i),
                                              ((u16)motion->y.w.i),
                                              entity_base->ground_height - 0x20) -
                                entity_base->ground_height;
                if (ground_height < entity->height_offset.parts.high) {
                    entity->height_offset.parts.high = ground_height;
                    entity->fall_ticks = 0;
                    motion->velocity_z.v = 0;
                    entity_base->flags1C |= ACTOR_GROUNDED;
                }
            }
        } else {
            if (!(sprite->flags & 0x40)) {
                u8 *direction_frames = sprite->frameTable;

                if (direction_frames == death_slot_d_direction_frames) {
                    entity->tail.scratch.death.velocity = 0;
                    entity->unk_A4.value = 0;
                } else if (direction_frames == death_slot_d_hurt_direction_frames || direction_frames == death_slot_d_defeat_direction_frames) {
                    entity->unk_A4.value -= 0x40000;
                    if (entity->unk_A4.value <= 0) {
                        entity->unk_A4.value = 0;
                    }
                } else if (direction_frames != death_slot_d_leap_launch_direction_frames && direction_frames != death_slot_d_leap_land_direction_frames &&
                           direction_frames != death_slot_d_leap_recover_direction_frames) {
                    entity->unk_A4.value = 0;
                }
            }

            height_step = entity->action_state_flags & 8;
            if (height_step == 0) {
                flags = (u16)entity->height_offset.parts.high;
                height_offset = entity->height_offset.parts.high;
                if (height_step < height_offset) {
                    height_step = flags - 8;
                    entity->height_offset.parts.high = height_step;
                } else {
                    height_step = height_offset < -8;
                    if (height_step != 0) {
                        height_step = flags + 8;
                        entity->height_offset.parts.high = height_step;
                    }
                }
            }
        }
    }
    flags = entity_base->flags1C;
    if (flags & 0x40000000) {
        entity_base->flags1C = flags & 0xBFFFFFFF;
        ground_height = sample_terrain_surface_height((sprite->tile_x << 6) | 0x20,
                                      (sprite->tile_y << 6) | 0x20,
                                      entity_base->ground_height - 0x20);
        if (ground_height < 0x200) {
            entity->height_offset.parts.high =
                entity->height_offset.parts.high +
                (entity_base->ground_height - ground_height);
            entity_base->ground_height = ground_height;
        }
    }
    motion->z.w.i = entity_base->ground_height +
                     entity->height_offset.parts.high -
                     entity->unk_A4.halves.high;
    sprite->flags |= 0x40;
}
