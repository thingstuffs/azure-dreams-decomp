#include "dungeon/level/room_flags.h"
#include "shared/audio_commands.h"
#include "shared/actor_status_flags.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_ids.h"
/* Actor creation and behavior, directional actions, and staged actor replacement effects. */
#include "shared/entity.h"
#include "dungeon/modules.h"
#include "shared/object_node.h"
#include "dungeon/modules/ovl_ccb000.h"
#include "shared/actor_action_flags.h"
#include "shared/object_flags.h"
#include "shared/sprite_frame_state.h"
#include "shared/gpu_packets.h"
#include "sdk/libgpu_packets.h"
#include "sdk/libgpu_types.h"
#include "dungeon/effect/shaded_quad_scratch.h"
#include "dungeon/effect.h"
#include "engine/cd.h"
#include "engine/graphics.h"
#include "dungeon/effect/screen.h"

void *(*const ccb000_spawn_entry)(s16,s16,s16,s32) = spawn_block_slot_c;
void (*const ccb000_update_entry)(ActorRecord *,ObjectPosition *,SpriteFrameState *) = update_block_motion_and_facing_slot_c;

/* Links a sprite effect, stores its owner value, copies its position, and sets neutral color and scale. */
void initialize_block_sprite_copy_slot_c(CL_CCB000_8017087C_Object *object, s32 field60_value, CL_CCB000_8017087C_CopyFields *source_coords)
{
    SpriteFrameState *part;
    ObjectPosition *copy;

    object->field60 = field60_value;
    register_node(&object->header, project_sprite_chain);

    part = object->header.sprite;
    part->tpage_abr = 0x20;
    part->flags |= 0xC;

    copy = object->header.position;
    copy->x.w.i = source_coords->x;
    copy->y.w.i = source_coords->y;
    copy->z.w.i = source_coords->z;

    part = object->header.sprite;
    part->scale_y = 0x1000;
    part->scale_x = 0x1000;
    part->color.c.b = 0x80;
    part->color.c.g = 0x80;
    part->color.c.r = 0x80;
}


/* Grows and brightens a rotating effect, then shrinks and fades it until its lifetime expires. */
void expand_then_shrink_effect(void *effect_arg, void *unused, SpriteFrameState *visual)
{
    CL_CCB000_80170920_S_80170920_0 *effect = effect_arg;
    s16 state;
    s32 fade_brightness;
    u8 brightness;

    state = effect->unk_1C.s;
    switch (state) {
    case 0:
        visual->scale_x += 0x258;
        visual->scale_y += 0x258;
        brightness = visual->color.c.b + 0xC;
        visual->color.c.b = brightness;
        visual->color.c.g = brightness;
        visual->color.c.r = brightness;
        if (visual->scale_x < 0x1770) {
            break;
        }
        effect->unk_1C.u++;
        break;
    case 1:
        visual->tpage_abr = 0x20;
        visual->color.c.b = 0x50;
        visual->color.c.g = 0x50;
        visual->color.c.r = 0x50;
        effect->unk_1C.u++;
        break;
    case 2:
        visual->tpage_abr = 0x60;
        effect->unk_24.s--;
        visual->scale_x -= 0x190;
        visual->scale_y -= 0x190;
        fade_brightness = (effect->unk_24.u << 7) /
                   effect->unk_26;
        visual->color.c.b = fade_brightness;
        visual->color.c.g = fade_brightness;
        visual->color.c.r = fade_brightness;
        break;
    }

    visual->angle_z += 0x190;
    if (effect->unk_24.u <= 0) {
        NODE_HEADER(effect)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}

/* Creates an actor at the supplied tile and height, selects its initial status, and installs its behavior. */
void *spawn_block_slot_c(s16 spawn_flags, s16 tile_x, s16 tile_y, s32 spawn_height)
{
    s32 kind;
    s32 flags0;
    s32 flags1;
    ActorRecord *result;
    ObjectNodeHeader *object;
    ObjectPosition *part0;
    SpriteFrameState *part1;
    ActorRecord *result_copy;

    result = 0;
    object = allocate_list_node(0x112, &scene_object_list_anchor.next);
    if (object != 0) {
        result = (void *)object;
        result = NODE_BODY(object);
        object->update_callback = update_block_motion_and_facing_slot_c;
        result->species = 20;
        register_node(object, project_sprite_chain);

        {
            void *handler;

            part0 = object->position;
            handler = block_slot_c_direction_frames;
            part0->z.w.i = spawn_height;
            part1 = object->sprite;
            kind = spawn_flags & 3;
            part1->tile_y = tile_y;
            result_copy = result;
            part1->frameTable = handler;
        }
        part1->tile_x = tile_x;

        if (kind == 1) {
            flags0 = result->flags14;
            flags1 = result->flags1C;
            flags0 |= 0x6000;
            flags1 |= 0x6000;
            result->flags14 = flags0;
            result->flags1C = flags1;
        } else if (kind >= 2) {
            flags0 = result->flags14;
            flags1 = result->flags1C;
            flags0 |= 0x2000;
            flags1 |= 0x2000;
            result->flags14 = flags0;
            result->flags1C = flags1;
        } else if (((spawn_flags & -4) << 16) == 0 &&
                   (result->flags14 & ACTOR_RESIST_SLEEP) == 0 &&
                   (generate_random_value() & 1) != 0) {
            set_or_clear_actor_status_slot(result, STATUS_SLEEP, (generate_random_value() & 0x3F) | 0x20);
            part1->frameTable = ccb000_frame_set_1;
        }

        initialize_actor_sprite_and_animation(object, part0, part1, spawn_flags);
        result_copy->action_id = 0xFF;
        result_copy->route_room = -1;
        result_copy->unk_8C.address = dispatch_block_turn_actions_slot_c;
        try_move_actor_to_valid_position(result_copy, part0, part1, result);
    }
    return result;
}

/*
 * Runs actor behavior callbacks, updates facing and sprite tint, and advances motion with terrain
 * landing checks.
 */
void update_block_motion_and_facing_slot_c(ActorRecord *entity, ObjectPosition *motion, SpriteFrameState *sprite)
{
    ActorRecord *actor = entity;
    s32 direction;
    s16 direction_copy;
    s32 direction_value;
    s16 old_direction;
    CL_CCB000_80170C24_Callback callback;
    u16 sprite_flags;
    s16 floor_height;
    s16 actor_height;
    s16 direction_index;

    if (g_dungeon_status.flags & 0x2000) {
        CL_CCB000_80170C24_Callback early_callback;

        early_callback = entity->unk_8C.run;
        if (early_callback == dispatch_block_turn_actions_slot_c) {
            early_callback(entity, motion, sprite, entity);
        } else {
            entity->movement_queue_state &= 0x7F;
        }
        return;
    }

    old_direction = entity->pending_turn_updates;
    if (refresh_actor_facing_and_lifecycle(entity, motion, sprite, entity) != 0) {
        return;
    }

    callback = entity->unk_8C.run;
    if (callback != 0) {
        callback(entity, motion, sprite, entity);
    }

    block_slot_c_callbacks[entity->action_id](entity, motion, sprite, entity);

    if ((s16)old_direction != entity->pending_turn_updates) {
        try_move_actor_to_valid_position(entity, motion, sprite, entity);
    }

    sprite_flags = sprite->flags;
    if (!(sprite_flags & 0x8000)) {
        direction_value = g_game_work.view.camera_rotation.parts.viewAngle + entity->facing + 0x100;
        direction = (direction_value >> 9) & 7;
        direction_index = direction;
        direction_copy = direction;

        if (entity->sprite_direction != direction_index) {
            u8 *tile_map = ((CL_CCB000_80170C24_S_80170C24_0 *)sprite)->unk_2C;
            if (tile_map != 0) {
                select_indirect_table_entry(sprite, tile_map[direction_index], sprite->unk_04);
            }
            entity->sprite_direction = direction;
        }

        if (dir_sprite_flag[direction_copy] != 0) {
            sprite->flags |= 1;
        } else {
            sprite->flags &= 0xFFFE;
        }

        if (!(actor->flags1C & 0x20)) {
            if (!(sprite->flags & 0x40)) {
                advance_sprite_animation_and_textures(sprite);
            }
        } else {
            sprite->flags |= 0x7000;
        }

        apply_monster_koyaw_data(actor->flags1C, (u8 *)sprite + 0xC);
    } else {
        if (sprite_flags & 0x0800) {
            sprite->flags = sprite_flags & 0x8FFF;
        } else {
            sprite->flags = sprite_flags | 0x7000;
        }
    }

    motion->x.v += motion->velocity_x.v;
    motion->y.v += motion->velocity_y.v;

    if (entity->action_state_flags & 8) {
        entity->fall_ticks = 0;
    } else {
        motion->velocity_z.v += (entity->fall_ticks) * 0x14000;
        entity->fall_ticks++;
    }

    entity->unk_90.value += motion->velocity_z.v;

    if (!(entity->action_state_flags & 4)) {
        floor_height = sample_terrain_surface_height((u16)motion->x.w.i,
                              (u16)motion->y.w.i,
                              (s16)(actor->ground_height - 0x20));
        if (floor_height < 0x200) {
            actor_height = actor->ground_height;
            if (entity->unk_90.parts.high + actor_height < floor_height) {
                actor->flags1C &= 0xF7FFFFFF;
            } else {
                if (floor_height >= actor_height) {
                    entity->unk_90.value = 0;
                } else {
                    entity->unk_90.parts.high = floor_height - actor->ground_height;
                }

                motion->velocity_z.v = 0;
                actor->flags1C |= 0x08000000;
                entity->fall_ticks = 0;
            }
            if (actor->flags1C & 0x40000000) {
                actor->flags1C &= 0xBFFFFFFF;
                floor_height = sample_terrain_surface_height((sprite->tile_x << 6) | 0x20,
                                      (sprite->tile_y << 6) | 0x20,
                                      (s16)(actor->ground_height - 0x20));
                entity->unk_90.parts.high += actor->ground_height - floor_height;
                actor->ground_height = floor_height;
            }
        } else {
            actor->flags1C &= 0xF7FFFFFF;
        }
    } else {
        actor->flags1C &= 0xF7FFFFFF;
    }

    motion->z.w.i =
        actor->ground_height + entity->unk_90.parts.high;
    sprite->flags |= 0x40;

}


/* Dispatches actor movement, attacks, spells, and status handling from dungeon flags and queued actions. */
void dispatch_block_turn_actions_slot_c(CL_CCB000_8017102C_S_8017102C_0 *state, void *motion, CL_CCB000_8017102C_S_8017102C_2 *sprite, CL_CCB000_8017102C_S_8017102C_1 *actor) {
 u16 terrain_flags;
 u8 *frames;
 s32 room;
 s32 actor_flags;
 u16 flags;
 if(g_dungeon_status.flags & 0x1000) {
  state->unk_9A=14;
  advance_block_path_slot_c(state,motion,sprite,actor);
  return;
 }
 if(actor->unk_25==0) {
  advance_actor_pending_action(state,motion,sprite,actor);
  if(sprite->unk_2C==ccb000_frame_set_1) return;
  sprite->unk_2C=block_slot_c_frame_set;
  select_sprite_entry(sprite,block_slot_c_frame_set[((g_game_work.view.camera_rotation.parts.viewAngle+actor->unk_2A+0x100)>>9)&7],0);
  return;
 }
 {
  if(actor->unk_1C & 0x200) {
   if(sprite->unk_2C==ccb000_frame_set_1) {
    state->unk_9A=13;
    state->unk_9B=1;
    state->unk_8C=0;
    actor->unk_1C &= 0xFFFBFFFF;
    return;
   }
   if(reset_actor_action_state(state,motion,sprite,block_slot_c_frame_set)!=0) return;
  }
  if(!(g_dungeon_status.flags & 0x2000)) {
   if(actor->unk_1C & 0x100) {
    begin_pushed_actor_move(state,motion,sprite,actor);
    return;
   }
   if(state->unk_9A!=14) {
    if(sprite->unk_2C!=block_slot_c_direction_frames) {
     sprite->unk_2C=block_slot_c_direction_frames;
     select_sprite_entry(sprite,block_slot_c_direction_frames[((g_game_work.view.camera_rotation.parts.viewAngle+actor->unk_2A+0x100)>>9)&7],0);
    }
    state->unk_9A=14;
   }
   state->unk_98 &= 0xFFF3;
   if(actor->unk_64!=0 && begin_ready_actor_directional_action(state,motion,sprite,block_slot_c_hurt_direction_frames)!=0) return;
   if(actor->unk_1C & 0x80000) {
    begin_actor_move_to_target_facing(state,motion,sprite,actor);
    update_block_parent_motion_slot_c(state,motion,sprite,actor);
    return;
   }
   if((can_entity_gain_level(actor)<<16)!=0 && (process_selected_actor_record(state,motion,sprite,actor)<<16)!=0)
    begin_block_action_23_slot_c(state,motion,sprite,actor);
  }
  room=find_active_rect_containing_point(sprite->tile.bytes.x,sprite->tile.bytes.y);
  sprite->unk_26=room;
  if(actor->unk_6D>0) {
   if(actor->unk_1C & 0x20) {
    update_actor_status_and_mp(actor);
    return;
   }
   if(sprite->tile.packed==reference_tile_position_alias) {
    choose_block_move_slot_c(state,motion,sprite,actor);
    return;
   }
   if(!(actor->unk_46 & 0x8000)) {
    if((!(g_dungeon_status.flags & 0x2000) || (check_entity_relation(actor,((CL_CCB000_8017102C_S_8017102C_3 *)primary_actor_record)->unk_58+0x20)<<16)==0)
       && (check_block_action_ready_slot_c(state,motion,sprite,0)<<16)!=0) {
     flags=actor->unk_46 | 0x4000;
     actor->unk_46=flags;
     if(!(flags & 0x8000)) {
      choose_block_move_slot_c(state,motion,sprite,actor);
      return;
     }
    } else return;
   }
   switch(actor->unk_46 & 0x3FFF) {
   case 8: case 9:
    if((try_begin_block_attack_slot_c(state,motion,sprite,actor)<<16)==0)
     begin_block_attack_slot_c(state,motion,sprite,actor);
    return;
   case 5: case 6: case 7:
    actor->unk_2A=get_rounded_facing_and_rounding_flag(sprite->tile.bytes.x,sprite->tile.bytes.y,reference_tile_object.tile_position.parts.tile_x,reference_tile_object.tile_position.parts.tile_y,&terrain_flags);
    if(primary_actor_record->action_id==17) {
     begin_actor_spell_action(state,motion,sprite,block_slot_c_spell_direction_frames,dispatch_block_turn_actions_slot_c);
     return;
    }
    /* A failed pursuit falls through to the same completion path as action 12. */
   case 12:
    update_actor_status_and_mp(actor);
    return;
   case 1: case 2: case 3:
    begin_actor_spell_action(state,motion,sprite,block_slot_c_spell_direction_frames,dispatch_block_turn_actions_slot_c);
    return;
   default:
    choose_block_move_slot_c(state,motion,sprite,actor);
    return;
   }
  }
  actor_flags=actor->unk_1C;
  if(!(actor_flags & 0x2000) && ((s8)room<0 || !(((CL_CCB000_8017102C_S_8017102C_5 *)((u8 *)dungeon_rooms+(s8)room*20))->unk_0C & 2)) && !(actor_flags & 0x430)) {
   if((test_neighbor_position_relation(sprite->tile.bytes.x,sprite->tile.bytes.y,reference_tile_object.tile_position.parts.tile_x,reference_tile_object.tile_position.parts.tile_y)<<16)!=0)
    actor->unk_2A=get_rounded_facing_and_rounding_flag(sprite->tile.bytes.x,sprite->tile.bytes.y,reference_tile_object.tile_position.parts.tile_x,reference_tile_object.tile_position.parts.tile_y,&terrain_flags);
  }
  if((g_dungeon_status.flags & 0x2000) || (sprite->unk_14 & 0x40)) return;
  frames=block_slot_c_direction_frames;
  if(sprite->unk_2C==frames) return;
 }
 sprite->unk_2C=frames;
 select_sprite_entry(sprite,*((((g_game_work.view.camera_rotation.parts.viewAngle+actor->unk_2A+0x100)>>9)&7)+frames),0);
}

/* Advances an actor along stored path tiles, updates tile occupancy, and selects walk or hop animation. */
void advance_block_path_slot_c(void *motion, ObjectPosition *update_param, void *entity, void *state) {
    ActorRecord *rounding_owner = motion;
    s32 tile_mask;
    s32 old_x;
    s32 old_y;
    s32 new_x;
    s32 new_y;
    s16 heading;
    s16 move_result;
    s16 stored_result;
    s32 result_code;

    if (((CL_CCB000_80171590_S_80171590_0 *)state)->unk_71.s <= 0) {
        return;
    }
    if (!((s32)((CL_CCB000_80171590_S_80171590_0 *)state)->unk_71.u > ((CL_CCB000_80171590_S_80171590_0 *)state)->unk_8A.s)) {
        return;
    }

    if (((CL_CCB000_80171590_S_80171590_1 *)entity)->unk_2C != block_slot_c_frame_set_2) {
        (*(u8 * *)((u8 *)entity + 0x2C)) = block_slot_c_frame_set_2;
        select_sprite_entry(
            entity,
            block_slot_c_frame_set_2[((g_game_work.view.camera_rotation.parts.viewAngle + ((CL_CCB000_80171590_S_80171590_0 *)state)->unk_2A + 0x100) >> 9) & 7],
            0);
    }

    old_x = ((CL_CCB000_80171590_S_80171590_1 *)entity)->unk_24;
    old_y = ((CL_CCB000_80171590_S_80171590_1 *)entity)->unk_25;
    tile_mask = 0x3000;
    if (((CL_CCB000_80171590_S_80171590_0 *)state)->unk_1C & 0x2000) {
        tile_mask = 0x300;
    }
    update_map_cell_flags_with_item_limit(old_x, old_y, tile_mask);

    heading = get_rounded_facing_and_rounding_flag(
        old_x,
        old_y,
        ((CL_CCB000_80171590_S_80171590_3 *)((u8 *)state + ((CL_CCB000_80171590_S_80171590_0 *)state)->unk_8A.s))->unk_74,
        ((CL_CCB000_80171590_S_80171590_3 *)((u8 *)state + ((CL_CCB000_80171590_S_80171590_0 *)state)->unk_8A.s))->unk_7C,
        &rounding_owner->action_state_flags);
    move_result = check_movement_clearance_and_height(heading, entity, state, 0x20);

    ((CL_CCB000_80171590_S_80171590_1 *)entity)->unk_24 =
        ((CL_CCB000_80171590_S_80171590_3 *)((u8 *)state + ((CL_CCB000_80171590_S_80171590_0 *)state)->unk_8A.s))->unk_74;
    ((CL_CCB000_80171590_S_80171590_1 *)entity)->unk_25 =
        ((CL_CCB000_80171590_S_80171590_3 *)((u8 *)state + ((CL_CCB000_80171590_S_80171590_0 *)state)->unk_8A.s))->unk_7C;
    ((CL_CCB000_80171590_S_80171590_0 *)state)->unk_8A.u++;

    new_x = ((CL_CCB000_80171590_S_80171590_1 *)entity)->unk_24;
    new_y = ((CL_CCB000_80171590_S_80171590_1 *)entity)->unk_25;
    tile_mask = 0x3000;
    if (((CL_CCB000_80171590_S_80171590_0 *)state)->unk_1C & 0x2000) {
        tile_mask = 0x300;
    }
    cycle_map_cell_flags(new_x, new_y, tile_mask);
    ((CL_CCB000_80171590_S_80171590_0 *)state)->unk_2A = heading;

    stored_result = move_result;
    result_code = move_result;
    if (result_code == 2) {
        if (!(g_dungeon_status.flags & 0x80)) {
            if (!(((CL_CCB000_80171590_S_80171590_1 *)entity)->unk_14 & 0x8000)) {
                begin_block_hop_slot_c(motion, update_param, entity, state);
                ((CL_CCB000_80171590_S_80171590_2 *)motion)->unk_A4 = stored_result;
            } else {
                ((CL_CCB000_80171590_S_80171590_2 *)motion)->unk_9A = 15;
            }
        } else {
            ((CL_CCB000_80171590_S_80171590_2 *)motion)->unk_9A = 15;
        }
    } else {
        if (result_code == 3 && !(g_dungeon_status.flags & 0x80) && !(((CL_CCB000_80171590_S_80171590_1 *)entity)->unk_14 & 0x8000)) {
            begin_block_hop_slot_c(motion, update_param, entity, state);
            ((CL_CCB000_80171590_S_80171590_2 *)motion)->unk_A4 = stored_result;
        } else {
            ((CL_CCB000_80171590_S_80171590_2 *)motion)->unk_9A = 15;
        }
    }

    ((CL_CCB000_80171590_S_80171590_2 *)motion)->unk_8C = 0;
    (*(u32 *)((u8 *)state + 0x1C)) |= 0x40000000;
    if (g_dungeon_status.flags & 0x80) {
        ((CL_CCB000_80171590_S_80171590_2 *)motion)->unk_96 = 0;
        return;
    }
    ((CL_CCB000_80171590_S_80171590_2 *)motion)->unk_96 = 8;
    {
        s32 step_count = ((CL_CCB000_80171590_S_80171590_0 *)state)->unk_71.u;
        if (step_count > 0) {
            ((CL_CCB000_80171590_S_80171590_2 *)motion)->unk_96 = 8 / step_count;
        }
    }
    return;
}

/* Chooses a clear movement direction, records the previous tile, and updates occupancy and turn counters. */
void choose_block_move_slot_c(Rec_func_800A9E70_arg0 *move_data, ObjectPosition *context, TileObject *position_data, ActorRecord *actor_data)
{
    u16 dungeon_flags = g_dungeon_status.flags;
    s32 limit_detour = 0;
    s16 detour_check;
    s32 actor_flags;
    s32 trial_angle;
    s32 current_angle;   /* also receives the blocker lookups below: retail keeps them in one register */
    u16 turn_flags;
    s16 turn_index;
    s16 *turn_table;
    s32 step_offset;
    EntityRec *blocker;

    if ((dungeon_flags & 0x4000) || (s8)actor_data->movement_queue_state >= 0) {
        if (actor_data->ai_mode >= 2 ||
            (s16)try_begin_block_attack_slot_c(move_data, context, position_data, actor_data) == 0) {
            update_actor_status_and_mp(actor_data);
            return;
        }
        if (g_dungeon_status.active_actor == actor_data) {
            actor_data->action_flags = 0xC008;
        }
        return;
    }
    if (!(dungeon_flags & 0x2000)) {
        return;
    }

    update_actor_proximity_flag(position_data, actor_data, 3, 6, &move_data->unk_9C.as_s8);
    actor_flags = actor_data->flags1C;
    if (actor_flags & 0x410) {
        if (actor_flags & 0x400) {
            current_angle = (s32)find_adjacent_actor(actor_data, position_data->tile_position.parts.tile_x, position_data->tile_position.parts.tile_y);
            blocker = (EntityRec *)current_angle;
            if (blocker != 0) {
                SpriteFrameState *blocker_owner = NODE_HEADER(blocker)->sprite;
                s16 target_angle = (s16)get_rounded_facing_and_rounding_flag(
                    position_data->tile_position.parts.tile_x, position_data->tile_position.parts.tile_y,
                    blocker_owner->tile_x, blocker_owner->tile_y,
                    &move_data->unk_98);
                actor_data->facing = target_angle;
                actor_data->movement_queue_state &= 0x7F;
                return;
            }
            if (!(actor_data->flags14 & 0x80000000)) {
                actor_data->flags14 |= 0x80000000;
                actor_data->facing += (generate_random_value() & 7) << 9;
            }
        } else {
            if (probe_directional_neighbor(actor_data, position_data->tile_position.parts.tile_x, position_data->tile_position.parts.tile_y, actor_data->facing) != 0) {
                actor_data->movement_queue_state &= 0x7F;
                return;
            }
        }
    } else if (actor_flags & 0x2000) {
        if (!(actor_data->action_flags & ACTOR_ACTION_PENDING)) {
            if (actor_flags & 0x20000) {
                s16 target_angle;
                s32 target_x;
                s32 target_y;
                u8 *turn_data;
                {
                    TileObject *target_position = &reference_tile_object;
                    s32 target_facing = ((u16)primary_actor_record->facing);
                    s32 offset_index =
                        ((actor_data->approach_direction + ((s16)target_facing >> 9)) & 7) << 1;
                    target_x = target_position->tile_position.parts.tile_x +
                        *(u16 *)((u8 *)dir_step_x + offset_index);
                    target_y = target_position->tile_position.parts.tile_y +
                        *(u16 *)((u8 *)dir_step_y + offset_index);
                }

                if (position_data->tile_position.parts.tile_x == (u16)target_x &&
                    position_data->tile_position.parts.tile_y == (u16)target_y) {
                    actor_data->movement_queue_state &= 0x7F;
                    return;
                }

                turn_data = (u8 *)&move_data->unk_98;
                target_angle = (s16)get_rounded_facing_and_rounding_flag(
                    position_data->tile_position.parts.tile_x, position_data->tile_position.parts.tile_y,
                    (s16)target_x, (s16)target_y, (u16 *)turn_data);
                actor_data->facing = target_angle;
                if (check_movement_clearance_and_height(target_angle, position_data, actor_data, 0x20) <= 0) {
                    actor_data->facing = (s16)get_rounded_facing_and_rounding_flag(
                        position_data->tile_position.parts.tile_x, position_data->tile_position.parts.tile_y,
                        reference_tile_object.tile_position.parts.tile_x, reference_tile_object.tile_position.parts.tile_y, (u16 *)turn_data);
                }
                if ((s16)test_neighbor_position_relation(
                        position_data->tile_position.parts.tile_x, position_data->tile_position.parts.tile_y,
                        reference_tile_object.tile_position.parts.tile_x, reference_tile_object.tile_position.parts.tile_y) != 0) {
                    limit_detour = 1;
                }
            } else {
                select_actor_route_target((u8 *)position_data, move_data->unk_9C.as_s8, (u8 *)actor_data,
                              &move_data->unk_98);
            }
        }
    } else if (position_data->room_index >= 0 &&
               dungeon_rooms[position_data->room_index].flags & ROOM_HOLY_BEAM) {
        select_actor_route_target((u8 *)position_data, move_data->unk_9C.as_s8, (u8 *)actor_data,
                      &move_data->unk_98);
    } else if (!(actor_data->action_flags & ACTOR_ACTION_PENDING)) {
        current_angle = (s32)probe_directional_neighbor(actor_data, position_data->tile_position.parts.tile_x, position_data->tile_position.parts.tile_y, actor_data->facing);
        blocker = (EntityRec *)current_angle;
        if (blocker != 0 &&
            (blocker->flags1C & ACTOR_PLAYER_SIDE) &&
            (s16)get_actor_height_difference(blocker, actor_data) < 0x81) {
            if (check_diagonal_side_height(
                    (actor_data->facing >> 9) & 0xFFFF,
                    position_data->tile_position.parts.tile_x, position_data->tile_position.parts.tile_y,
                    (s16)(actor_data->ground_height - 0x20)) != 0) {
                actor_data->movement_queue_state &= 0x7F;
                return;
            }
        }

        if (actor_data->flags1C & ACTOR_PLAYER_AWARE) {
            TileObject *target_position = &reference_tile_object;
            actor_data->facing = (s16)get_rounded_facing_and_rounding_flag(
                position_data->tile_position.parts.tile_x, position_data->tile_position.parts.tile_y,
                target_position->tile_position.parts.tile_x, target_position->tile_position.parts.tile_y, &move_data->unk_98);
            if ((s16)test_neighbor_position_relation(
                    position_data->tile_position.parts.tile_x, position_data->tile_position.parts.tile_y,
                    target_position->tile_position.parts.tile_x, target_position->tile_position.parts.tile_y) != 0) {
                if (get_actor_height_difference(primary_actor_record, actor_data) < 0x81) {
                    if (check_diagonal_side_height(
                            (actor_data->facing >> 9) & 0xFFFF,
                            position_data->tile_position.parts.tile_x,
                                position_data->tile_position.parts.tile_y,
                            (s16)(actor_data->ground_height - 0x20)) != 0) {
                        actor_data->movement_queue_state &= 0x7F;
                        return;
                    }
                }
            }
        } else {
            select_actor_route_target((u8 *)position_data, move_data->unk_9C.as_s8, (u8 *)actor_data,
                          &move_data->unk_98);
        }
    }

    turn_index = 0;
    turn_table = actor_turn_angle_offsets;

    for (; turn_index < 8; turn_index++) {
        turn_flags = move_data->unk_98;
        current_angle = actor_data->facing;
        if (turn_flags & 2) {
            trial_angle = current_angle - turn_table[turn_index];
        } else {
            trial_angle = current_angle + turn_table[turn_index];
        }

        if (check_movement_clearance_and_height(trial_angle, position_data, actor_data, 0x20) > 0) {
            if (turn_index >= 3) {
                detour_check = limit_detour;
                if (detour_check != 0) {
                    actor_data->movement_queue_state &= 0x7F;
                    return;
                }
            }

            actor_data->facing = trial_angle;
            /* remember the cell in the actor's trail of visited cells */
            (((u8 *)actor_data + (actor_data->movement_queue_state & 0x7F)))[0x74] = position_data->tile_position.parts.tile_x;
            (((u8 *)actor_data + (actor_data->movement_queue_state & 0x7F)))[0x7C] = position_data->tile_position.parts.tile_y;
            actor_data->movement_queue_state++;

            update_map_cell_flags_with_item_limit(
                position_data->tile_position.parts.tile_x, position_data->tile_position.parts.tile_y,
                (actor_data->flags1C & ACTOR_PLAYER_SIDE) ? 0x300 : 0x3000);

            {
                u8 *x_step;

                x_step = (u8 *)dir_step_x;
                step_offset = (actor_data->facing >> 8) & 0xE;
                x_step += step_offset;
                position_data->tile_position.parts.tile_x += *x_step;
                position_data->tile_position.parts.tile_y += *((u8 *)dir_step_y + step_offset);
            }

            cycle_map_cell_flags(
                position_data->tile_position.parts.tile_x, position_data->tile_position.parts.tile_y,
                (actor_data->flags1C & ACTOR_PLAYER_SIDE) ? 0x300 : 0x3000);
            break;
        }

        if (turn_index == 0 &&
            *(u16 *)(&reference_tile_object.tile_position.parts.tile_x) != *(u16 *)&position_data->tile_position.parts.tile_x) {
            if ((s16)check_entity_relation(actor_data,
                    NODE_BODY(primary_actor_record->previous_actor_header)) != 0) {
                return;
            }
        }

    }

    if (turn_index >= 8) {
        actor_data->movement_queue_state &= 0x7F;
        actor_data->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        update_actor_status_and_mp(actor_data);
        return;
    }

    {
        actor_data->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        move_data->unk_9C.as_u8 = position_data->room_index;
        actor_data->pending_turn_updates--;
        g_dungeon_status.activity_counts.parts.pending_movement_count++;
    }
    if (actor_data->pending_turn_updates == 0) {
        actor_data->movement_queue_state &= 0x7F;
        return;
    }

    turn_index = sample_terrain_surface_height(
        (position_data->tile_position.parts.tile_x << 6) | 0x20,
        (position_data->tile_position.parts.tile_y << 6) | 0x20,
        (s16)(actor_data->ground_height - 0x20));
    if (turn_index < 0x200) {
        actor_data->ground_height = turn_index;
    }
}

/*
 * Sets action state 0x10, clears its tick, and selects the local eight-way sprite frame table
 * using actor facing relative to the camera.
 */
void begin_block_hop_slot_c(ActorRecord *state, ObjectPosition *unused_position, CL_CCB000_80171F58_S_80171F58_1 *render_state, ActorRecord *entity) {
    state->action_id = 0x10;
    state->action_phase = 0;
    render_state->unk_2C = block_slot_c_hop_start_direction_frames;
    select_sprite_entry(render_state, *((((s32) (g_game_work.view.camera_rotation.parts.viewAngle + entity->facing + 0x100) >> 9) & 7) + block_slot_c_hop_start_direction_frames), 0);
}

/* Starts a directional attack on a compatible nearby actor when height and dungeon activity allow it. */
s32 try_begin_block_attack_slot_c(Rec_func_800A9E70_arg0 *action_state, ObjectPosition *motion_param, void *sprite_arg, ActorRecord *actor)
{
    s32 target_angle;
    u16 status_flags;
    u8 actor_flags;
    s32 unused[2]; /* never accessed: retail's frame reserves 8 bytes for this unused local */

    actor_flags = actor->movement_queue_state;
    actor_flags &= 0x7F;
    actor->movement_queue_state = actor_flags;
    if (g_dungeon_status.flags & 0x2000) {
        return -1;
    }

    target_angle = probe_directional_neighbor(actor, ((CL_CCB000_80171FBC_S_80171DA0_1 *)sprite_arg)->unk_24,
                           ((CL_CCB000_80171FBC_S_80171DA0_1 *)sprite_arg)->unk_25, actor->facing);
    if ((check_entity_interaction_compatibility(actor, target_angle) << 16) == 0) {
        return 0;
    }

    status_flags = g_dungeon_status.flags;
    if (status_flags & 0x2000) {
        return -1;
    }
    if (!(actor->action_flags & ACTOR_ACTION_PENDING) && (status_flags & 8)) {
        return -1;
    }
    if ((u16)(-get_actor_height_difference(target_angle, actor) + 0x40) >= 0x81U) {
        return 0;
    }
    if ((try_claim_dungeon_action_slot(actor) << 16) != 0) {
        return -1;
    }

    apply_camera_offset_and_select_target(NODE_HEADER(actor), motion_param, 8, 0x300);
    if ((try_claim_dungeon_action_slot(actor) << 16) == 0) {
        action_state->unk_9A.as_u8 = 0x11;
        action_state->unk_9B.as_u8 = 0;
        action_state->unk_8C = 0;
        actor->accuracy = 0x7C;
        actor->attack_bonus = 0;
        ((CL_CCB000_80171FBC_S_80171DA0_1 *)sprite_arg)->unk_2C = block_slot_c_direction_frames;
        select_sprite_entry(sprite_arg, block_slot_c_direction_frames[((g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100) >> 9) & 7], 0);
        actor->pending_turn_updates--;
        prepare_directional_attack(actor, sprite_arg, actor->facing, 1, 0);
        return 1;
    }
    return -1;
}

/* Claims the actor action slot and starts a directional attack when dungeon activity allows it. */
void begin_block_attack_slot_c(CL_CCB000_80172180_S_80172180_1 *state, s32 position, CL_CCB000_80172180_S_80172180_2 *render_state, void *entity) {
    ((CL_CCB000_80172180_S_80172180_0 *)entity)->unk_71 = (u8) (((CL_CCB000_80172180_S_80172180_0 *)entity)->unk_71 & 0x7F);
    if (!(dungeon_status_flags_alias & 0x2000) && ((try_claim_dungeon_action_slot(entity) << 0x10) == 0)) {
        apply_camera_offset_and_select_target(entity - 0x20, position, 8, 0x300);
        if ((try_claim_dungeon_action_slot(entity) << 0x10) == 0) {
            state->action = 0x11;
            state->handler = 0;
            state->action_tick = 0;
            render_state->unk_2C = block_slot_c_direction_frames;
            select_sprite_entry(render_state, *((((s32) (g_game_work.view.camera_rotation.parts.viewAngle + ((CL_CCB000_80172180_S_80172180_0 *)entity)->unk_2A + 0x100) >> 9) & 7) + block_slot_c_direction_frames), 0);
            ((CL_CCB000_80172180_S_80172180_0 *)entity)->unk_6D = (u8) (((CL_CCB000_80172180_S_80172180_0 *)entity)->unk_6D - 1);
            prepare_directional_attack(entity, render_state, ((CL_CCB000_80172180_S_80172180_0 *)entity)->unk_2A, 1, 0);
            ((CL_CCB000_80172180_S_80172180_0 *)entity)->unk_84 = 0x7C;
            ((CL_CCB000_80172180_S_80172180_0 *)entity)->unk_85 = 0;
        }
    }
}

/* Checks actor proximity and dungeon activity, dispatching movement or reporting readiness for an action. */
s32 check_block_action_ready_slot_c(void *entity_arg, ObjectPosition *primary_context_arg, void *secondary_context_arg, s32 force_state_arg) {
    s16 state_type;
    s32 result;
    ActorRecord *entity = entity_arg;

    state_type = (s16)relink_entity_and_clear_high_flag(primary_context_arg, secondary_context_arg, entity, 3, 6, (void *)entity + 0x9C);
    if (state_type < 0) return 0;
    if ((force_state_arg << 0x10) != 0) {
        choose_block_move_slot_c((Rec_func_800A9E70_arg0 *)entity, primary_context_arg, secondary_context_arg, entity);
        result = 0;
        return result;
    }
    switch (state_type) {
    case 0:
        entity->action_id = 0xE;
        update_actor_status_and_mp(entity);
        result = 0;
        return result;
    case 2:
        choose_block_move_slot_c((Rec_func_800A9E70_arg0 *)entity, primary_context_arg, secondary_context_arg, entity);
        result = 0;
        return result;
    case 1:
        entity->movement_queue_state = entity->movement_queue_state & 0x7F;
        if ((has_pending_dungeon_activity(entity) << 0x10) != 0) {
            break;
        }
                                /* fall through */
    default:
        entity->movement_queue_state = entity->movement_queue_state & 0x7F;
        if ((g_dungeon_status.flags & 8) == 0) {
            result = 1;
            return result;
        }
        break;
    }
    result = 0;
    entity->action_flags = entity->action_flags & 0x7FFF;
    return result;
}

/*
 * When tile movement finishes, spends MP and advances status timers; installs the turn-action
 * dispatcher and clears its counter only after a positive signed floor-trap check. /
 */
void finish_block_tile_move_slot_c(ActorRecord *state_arg,ObjectPosition *position,SpriteFrameState *render_state,ActorRecord *entity) {
    ActorRecord *state=state_arg;
    if (update_actor_movement_to_tile(state,position,render_state,entity) != 0) {
        spend_actor_mp(entity, 4);
        advance_status_timers(entity);
        if ((check_actor_floor_trap(render_state, entity) << 0x10) > 0) {
            state->unk_8C.run = dispatch_block_turn_actions_slot_c;
            state->unk_90.value = 0;
        }
    }
}

/* Animates a hop to the actor tile, spends MP, advances status timers, and checks for floor traps. */
void update_block_hop_slot_c(ActorRecord *action, ObjectPosition *motion, SpriteFrameState *map_entry, ActorRecord *actor) {
    u16 facing_output;
    s32 move_frames;
    s16 next_move_frame;
    s16 height_frame;
    s32 actor_flags;
    s32 scaled_height_delta;
    s32 move_value;
    s32 flags_mask;
    s32 move_operand;
    u16 timer_or_flags;
    s32 phase;

    phase = action->action_phase;
    switch (phase) {
    case 0:
        if (!(map_entry->flags & 0x6000)) {
            break;
        }
        map_entry->frameTable = block_slot_c_hop_direction_frames;
        select_sprite_entry(map_entry, block_slot_c_hop_direction_frames[((g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100) >> 9) & 7], 0);
        action->action_state_flags = (u16) (action->action_state_flags | 8);
        actor->flags1C = (actor->flags1C & ACTOR_GROUNDED_CLEAR_MASK);
        action->unk_9E = 5;
        action->unk_A0.value = 0;
        action->action_phase = (u8) (action->action_phase + 1);
        action->unk_A4.halves.high.s = sample_terrain_surface_height((map_entry->tile_x << 6) | 0x20,
            (map_entry->tile_y << 6) | 0x20, (s16) (actor->ground_height - 0x20));
        action->unk_A8 = motion->z.w.i;
                        /* fall through */
    case 1:
        move_frames = action->unk_9E;
        action->unk_90.value = (s32) (action->unk_90.value - action->unk_A0.value);
        if (move_frames != 0) {
            move_value = map_entry->tile_x;
            move_operand = motion->x.w.i;
            move_value <<= 6;
            move_operand -= 0x20;
            move_value = ((move_value - move_operand) << 0x10) / move_frames;
            move_operand = motion->y.w.i;
            motion->velocity_x.v = move_value;
            move_value = map_entry->tile_y;
            move_operand -= 0x20;
            move_value <<= 6;
            move_value -= move_operand;
            move_operand = action->unk_9E;
            move_value = (move_value << 0x10) / move_operand;
            motion->velocity_y.v = move_value;
            if (action->unk_A4.halves.low.s == 3) {
                action->unk_A0.value = (s32) ((0 - rsin(action->unk_9E * 0x155))
                    << 9);
                action->unk_90.value += action->unk_A0.value;
            } else {
                motion->velocity_z.v = 0;
                height_frame = (action->unk_9E);
                switch (height_frame) {
                case 6:
                    flags_mask = 0xF7FF0000;
                    action->unk_90.value = (s32) (0xFFFE0000 - ((action->unk_A4.halves.high.s
                        - action->unk_A8) << 0x10));
                    flags_mask |= 0xFFFF;
                    actor->flags1C = (actor->flags1C & flags_mask);
                    break;
                case 5:
                    flags_mask = 0xF7FF0000;
                    action->unk_90.value = (s32) (0 - ((action->unk_A4.halves.high.s
                        - action->unk_A8) << 0x10));
                    flags_mask |= 0xFFFF;
                    actor->flags1C = (actor->flags1C & flags_mask);
                    break;
                case 4:
                    scaled_height_delta = (action->unk_A4.halves.high.s
                        - action->unk_A8) * 3;
                    action->unk_90.value = (s32) (0 - ((scaled_height_delta / 4) << 0x10));
                    actor->flags1C = (actor->flags1C & ACTOR_GROUNDED_CLEAR_MASK);
                    break;
                case 3:
                    action->unk_90.value = (s32) (0 - ((((action->unk_A4.halves.high.s
                        - action->unk_A8) * 2) / 5) << 0x10));
                    break;
                default:
                    action->unk_90.value = 0;
                    break;
                }
            }
        }
        next_move_frame = action->unk_9E - 1;
        action->unk_9E = next_move_frame;
        if (next_move_frame < 0) {
            action->unk_90.value = 0;
            action->action_state_flags = (u16) (action->action_state_flags & 0xFFF7);
            actor->flags1C = (actor->flags1C | ACTOR_GROUNDED);
            action->action_phase = (u8) (action->action_phase + 1);
        }
                        /* fall through */
    case 2:
        if (actor->flags1C & ACTOR_GROUNDED) {
            action->action_state_flags = (u16) (action->action_state_flags & 0xFFF7);
            motion->velocity_z.v = 0;
            motion->velocity_y.v = 0;
            motion->velocity_x.v = 0;
            set_record_integer_tile_center(motion, map_entry->tile_x, map_entry->tile_y);
            map_entry->frameTable = block_slot_c_landing_direction_frames;
            select_sprite_entry(map_entry, block_slot_c_landing_direction_frames[((g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100) >> 9) & 7], 0);
            initialize_timed_motion_step(4, 8);
            emit_scattered_effects_unless_blocked(motion);
            action->action_phase = 3U;
        }
        break;
    default:
        break;
    }
    timer_or_flags = action->action_timer - 1;
    action->action_timer = timer_or_flags;
    if ((timer_or_flags << 0x10) <= 0) {
        motion->velocity_z.v = 0;
        motion->velocity_y.v = 0;
        motion->velocity_x.v = 0;
        set_record_integer_tile_center(motion, map_entry->tile_x, map_entry->tile_y);
        spend_actor_mp(actor, 4);
        advance_status_timers(actor);
        if (g_dungeon_status.activity_counts.parts.pending_movement_count != 0) {
            g_dungeon_status.activity_counts.parts.pending_movement_count = (s16) ((u16) g_dungeon_status.activity_counts.parts.pending_movement_count - 1);
        }
        actor_flags = actor->flags1C;
        if (actor_flags & 0x2000) {
            timer_or_flags = actor->action_flags;
            if (timer_or_flags & 0x8000) {
                actor->action_flags = timer_or_flags & 0x7FFF;
            }
        } else if (!(actor_flags & 0x410)) {
            if (actor_flags & 0x20000) {
                actor->facing = get_rounded_facing_and_rounding_flag(map_entry->tile_x,
                    map_entry->tile_y, reference_tile_object.tile_position.parts.tile_x, reference_tile_object.tile_position.parts.tile_y, &facing_output);
            }
        }
        if ((check_actor_floor_trap(map_entry, actor) << 0x10) > 0) {
            ((CL_CCB000_80172458_S_80172458_0 *)action)->unk_8C = dispatch_block_turn_actions_slot_c;
            on_actor_status_updated(actor);
        }
    }
}

/*
 * Installs the local turn-action dispatcher after linked motion completes and the signed
 * floor-trap check returns positive.
 */
void finish_block_linked_motion_slot_c(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if ((update_linked_actor_motion(body, position, sprite, actor) != 0) && ((check_actor_floor_trap(sprite, actor) << 0x10) > 0)) {
        body->unk_8C.address = &dispatch_block_turn_actions_slot_c;
    }
}

/* Times an attack animation and sound, resolves its hit, then spends MP and advances status timers. */
void update_block_attack_slot_c(ActorRecord *action, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor)
{
    s32 state;
    s32 next_state;
    s32 start_state;
    u16 timer;

    state = action->action_phase;
    start_state = 1;
    switch (state) {
    case 0:
        action->action_phase = start_state;
                        /* fall through */
    case 1:
        if (sprite->flags & 0x8000) {
            action->action_phase = 3;
            sprite->flags |= 0x6000;
            resolve_attack_damage_and_effects(actor, sprite, actor->facing, 1);
            return;
        }

        motion->velocity_z.v = 0;
        motion->velocity_y.v = 0;
        motion->velocity_x.v = 0;
        sprite->frameTable = block_slot_c_attack_direction_frames;
        select_sprite_entry(sprite,
            block_slot_c_attack_direction_frames[((g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100) >> 9) & 7],
            0);
        next_state = action->action_phase;
        action->action_timer = 0;
        next_state++;
        action->action_phase = next_state;
        return;
    case 2:
        timer = action->action_timer + 1;
        action->action_timer = timer;
        if ((s16)timer == 7 || (sprite->flags & 0x8000)) {
            resolve_attack_damage_and_effects(actor, sprite, actor->facing, 1);
        }
        if (action->action_timer == 6) {
            play_sound_if_enabled(0x808);
        }
        if (action->action_timer == 8) {
            sprite->flags |= 0x0800;
        }
        if (action->action_timer == 15 ||
            (sprite->flags & 0x8000)) {
            sprite->flags &= 0xF7FF;
            next_state = action->action_phase;
            next_state++;
            action->action_phase = next_state;
        }
        return;
    case 3:
        if (sprite->flags & 0xE000) {
            spend_actor_mp(actor, 0x100);
            ((CL_CCB000_801729A8_S_801729A8_0 *)action)->unk_8C = dispatch_block_turn_actions_slot_c;
            g_dungeon_status.active_actor = 0;
            advance_status_timers(actor);
            actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        }
        return;
    default:
        return;
    }
}

/* Selects a queued spell and target, creates its visual effect, and waits for animation and CD completion. */
void update_block_spell_slot_c(ActorRecord *work, ObjectPosition *position, SpriteFrameState *entity,
    CL_CCB000_80172BCC_S_func_80C953CC_4 *actor)
{
    CL_CCB000_80172BCC_S_func_80C953CC_9 *part;
    s32 alternate = 0;

    switch (work->action_phase) {
    case 0:
        if (actor->unk_1C & ACTOR_PLAYER_SIDE) {
            switch (actor->unk_46 & 0x3FFF) {
            case 7:
                alternate = 1;
                /* fallthrough */
            case 3:
                part = (CL_CCB000_80172BCC_S_func_80C953CC_9 *)((u8 *)actor + 0xE);
                break;
            case 6:
                alternate = 1;
                /* fallthrough */
            case 2:
                part = (CL_CCB000_80172BCC_S_func_80C953CC_9 *)((u8 *)actor + 0xB);
                break;
            case 5:
                alternate = 1;
                /* fallthrough */
            case 1:
                part = (CL_CCB000_80172BCC_S_func_80C953CC_9 *)((u8 *)actor + 8);
                break;
            default:
                part = 0;
                break;
            }
        } else {
            switch (actor->unk_46 & 0x3FFF) {
            case 3:
                part = (CL_CCB000_80172BCC_S_func_80C953CC_9 *)((u8 *)actor + 0xE);
                break;
            case 2:
                part = (CL_CCB000_80172BCC_S_func_80C953CC_9 *)((u8 *)actor + 0xB);
                break;
            case 1:
                part = (CL_CCB000_80172BCC_S_func_80C953CC_9 *)((u8 *)actor + 8);
                break;
            default:
                part = 0;
                break;
            }
        }

        if (part->unk_00 != 0) {
            void *target_actor;
            SpriteFrameState *target_entity;

            (work->action_state_flags) &= 0xFF7F;
            if ((s8)alternate) {
                actor->unk_60 = target_actor = primary_actor_record;
                target_entity = NODE_HEADER(target_actor)->sprite;
                actor->unk_72.u8 = target_entity->tile_x;
                actor->unk_73.u8 = target_entity->tile_y;
            } else if (item_action_definitions[part->unk_00].kind == 2) {
                if ((target_actor = actor->unk_60) != 0) {
                    target_entity = NODE_HEADER(target_actor)->sprite;
                    actor->unk_72.u8 = target_entity->tile_x;
                    actor->unk_73.u8 = target_entity->tile_y;
                }
            } else {
                s32 target_x;
                s32 target_y;

                actor->unk_60 =
                    scan_actor_along_heading(actor, entity->tile_x,
                                  entity->tile_y,
                                  actor->unk_2A, 0x10);
                target_x = abs(actor->unk_72.s8);
                target_y = abs(actor->unk_73.s8);
                actor->unk_72.u8 = target_x;
                actor->unk_73.u8 = target_y;
            }

            if (create_actor_spell_effect(actor, part, alternate, &work->action_state_flags) != 0) {
                work->action_phase++;
            }
        } else {
            CL_CCB000_80172BCC_S_func_80C953CC_5 *active_actor;

            position->velocity_z.v = 0;
            position->velocity_y.v = 0;
            position->velocity_x.v = 0;
            set_record_integer_tile_center(position, entity->tile_x,
                          entity->tile_y);
            active_actor = primary_actor_record;
            g_dungeon_status.active_actor = 0;
            (active_actor->unk_A6)--;
            advance_status_timers(actor);
            actor->unk_6D--;
            work->unk_8C.address = dispatch_block_turn_actions_slot_c;
            actor->unk_73.u8 = 0;
            actor->unk_72.u8 = 0;
            actor->unk_46 &= 0x7FFF;
        }
        break;

    case 1:
        if (get_cd_command_queue_depth() != 0) {
            entity->flags |= 0x800;
            break;
        }

        entity->flags &= 0xF7FF;
        work->action_phase++;
        actor = allocate_flagged_object_node(0x212);
        if (actor != 0) {
            CL_CCB000_80172BCC_S_func_80C953CC_6 *transform;
            CL_CCB000_80172BCC_S_func_80C953CC_7 *node;
            CL_CCB000_80172BCC_S_func_80C953CC_8 *model;

            initialize_block_sprite_copy_slot_c(actor, work, position);
            transform = NODE_BODY(actor);
            transform->unk_24 = 10;
            transform->unk_26 = 10;
            node = actor->unk_08;
            actor->unk_10 = expand_then_shrink_effect;
            node->unk_0A -= 0x1E;
            model = actor->unk_0C;
            model->unk_10 = 0x60;
            model->unk_06 = 6;
            model->unk_1E = 0;
            model->unk_1C = 0;
            model->unk_0E = 0;
            model->unk_0D = 0;
            model->unk_0C = 0;
            *(CL_CCB000_80172BCC_Copy12 *)((u8 *)actor + 0x9A) = block_slot_c_spell_sprite_source;
            model->unk_08 = (u8 *)actor + 0x9A;
        }
        play_sound_if_enabled(0x703);
        break;

    case 2:
        if ((entity->unk_04 == 5 &&
             (entity->flags & 0x1000)) ||
            (entity->flags & 0xE000)) {
            work->action_timer = 0x20;
            work->action_state_flags |= 0x80;
            work->action_phase++;
        }
        break;

    case 3:
        part = (CL_CCB000_80172BCC_S_func_80C953CC_9 *)((u8 *)((s32 *)&g_dungeon_status.active_actor) - 0x0C);
        if (part->unk_0C == 0) {
            work->action_timer = 0;
        }
        if (!(entity->flags & 0xE000)) {
            break;
        }

        position->velocity_z.v = 0;
        position->velocity_y.v = 0;
        position->velocity_x.v = 0;
        set_record_integer_tile_center(position, entity->tile_x,
                      entity->tile_y);
        if (entity->frameTable != block_slot_c_direction_frames) {
            s32 direction;

            (entity->frameTable) = block_slot_c_direction_frames;
            direction = (g_game_work.view.camera_rotation.parts.viewAngle + actor->unk_2A + 0x100) >> 9;
            select_sprite_entry(entity, block_slot_c_direction_frames[direction & 7], 0);
        }
        if (part->unk_0C != 0) {
            break;
        }

        part->unk_0A--;
        work->unk_8C.address = dispatch_block_turn_actions_slot_c;
        advance_status_timers(actor);
        actor->unk_73.u8 = 0;
        actor->unk_72.u8 = 0;
        actor->unk_6D--;
        actor->unk_46 &= 0x7FFF;
        play_sound_if_enabled(AUDIO_FADE_CD_FAST);
        break;
    }
}

/* Applies the actor value change, emits impact visuals, and returns to normal behavior after the timed
   reaction. */
void update_block_value_reaction_slot_c(CL_CCB000_801730E0_S_801730E0_0 *state, ObjectPosition *motion, SpriteFrameState *action, ActorRecord *entity) {
    s16 phase;
    u16 ticks_left;
    s16 wait_ticks;
    u8 *next_script;

    phase = state->phase;
    switch (phase) {
    case 0:
        apply_clamped_actor_value_delta(entity);
        motion->velocity_y.v = 0;
        motion->velocity_x.v = 0;
        emit_scattered_effects_unless_blocked(motion);
        emit_scattered_effects_unless_blocked(motion);
        emit_scattered_effects_unless_blocked(motion);
        emit_scattered_effects_unless_blocked(motion);
        initialize_timed_motion_step(4, 6);
        state->phase = state->phase + 1;
        if (entity->hp != 0) {
            if (action->flags & 0x8000) {
                state->timer.s = 0;
                state->phase = 2;
                return;
            }
            wait_ticks = -1U;
            if (entity->flags1C & (ACTOR_MP_EMPTY | ACTOR_PARALYZED | ACTOR_ASLEEP))
                wait_ticks = 8;
            state->timer.s = wait_ticks;
        } else {
            motion->velocity_z.v = 0;
            motion->velocity_y.v = 0;
            motion->velocity_x.v = 0;
            begin_actor_display_action(state, motion, action, &block_slot_c_defeat_direction_frames);
            return;
        }
    case 1:
        if (state->timer.u > 0) {
            ticks_left = state->timer.s - 1;
            state->timer.s = ticks_left;
        } else {
            if (action->flags & 0x6000)
                state->timer.s = 0;
        }
        if (state->timer.u != 0)
            return;
        if (entity->hp == 0) {
            motion->velocity_z.v = 0;
            motion->velocity_y.v = 0;
            motion->velocity_x.v = 0;
            begin_actor_display_action(state, motion, action, &block_slot_c_defeat_direction_frames);
            return;
        }
        initialize_timed_motion_step(1, 1);
        state->timer.s = 8;
        state->phase = state->phase + 1;
        return;
    case 2:
        ticks_left = state->timer.s - 1;
        state->timer.s = ticks_left;
        if ((ticks_left << 0x10) > 0)
            return;
        motion->velocity_z.v = 0;
        motion->velocity_y.v = 0;
        motion->velocity_x.v = 0;
        set_record_integer_tile_center(motion, action->tile_x, action->tile_y);
        if (((s32)g_dungeon_status.pending_display_owner) == ((u8 *)entity - 0x20)) {
            g_dungeon_status.pending_display_owner = ((s32)g_dungeon_status.pending_display_owner) & 0x7FFFFFFF;
        }
        next_script = dispatch_block_turn_actions_slot_c;
        state->unk_8C = next_script;
        return;
    }
}

/* Runs the shared actor defeat and removal sequence with the supplied callback arguments. */
void update_block_defeat_slot_c(ActorRecord *state,ObjectPosition *position,SpriteFrameState *render_state,ActorRecord *entity) {
    update_actor_defeat_removal(state,position,render_state,entity);
}

/* Runs the shared hop and shrink sequence for the actor with the supplied callback arguments. */
void update_block_hop_shrink_slot_c(ActorRecord *state,ObjectPosition *position,SpriteFrameState *render_state,ActorRecord *entity) {
    update_actor_hop_and_shrink(state,position,render_state,entity);
}

/* Runs the shared actor removal sequence with the supplied callback arguments. */
void update_block_removal_slot_c(ActorRecord *state,ObjectPosition *position,SpriteFrameState *render_state,ActorRecord *entity) {
    advance_actor_removal(state,position,render_state,entity);
}

/*
 * Runs update_actor_hop_and_grow and installs dispatch_block_turn_actions_slot_c when it returns
 * nonzero.
 */
void finish_block_hop_grow_slot_c(ActorRecord *state,ObjectPosition *position,SpriteFrameState *render_state,ActorRecord *entity) {
    if (update_actor_hop_and_grow(state,position,render_state,entity) != 0) {
        state->unk_8C.run = dispatch_block_turn_actions_slot_c;
    }
}

/* Maintains the status-slot-1 animation, services pending actions, and restores behavior when the
   status clears. */
void update_block_status_animation_slot_c(void *action, ObjectPosition *context, SpriteFrameState *sprite_in, ActorRecord *actor_in)
{
    s32 state;
    void *actor_to_check;
    DungeonGlobalStatus *status;
    s32 actor_flags;

    state = ((CL_CCB000_8017339C_S_80173D4C_0 *)action)->unk_9B;
    switch (state) {
    case 0:
        if (!(sprite_in->flags & 0xE000)) {
            return;
        }
        sprite_in->frameTable = ccb000_frame_set_1;
        select_sprite_entry(sprite_in,
            ccb000_frame_set_1[((g_game_work.view.camera_rotation.parts.viewAngle + actor_in->facing + 0x100) >> 9) & 7],
            0);
        {
            DungeonGlobalStatus *counter_base;

            counter_base = &g_dungeon_status;
            counter_base->activity_counts.parts.pending_action_count =
                ((u16)counter_base->activity_counts.parts.pending_action_count) - 1;
        }
        ((CL_CCB000_8017339C_S_80173D4C_0 *)action)->unk_9B++;
        return;

    case 1:
        if ((get_entity_effect_value(actor_in, STATUS_SLEEP) << 16) != 0) {
            status = &g_dungeon_status;
            if (status->flags & 0x1000) {
                return;
            }
            if (actor_in->hp_delta != 0) {
                if (begin_ready_actor_directional_action(action, context, sprite_in, 0) != 0) {
                    return;
                }
            }
            if (actor_in->mp == 0) {
                if (status->flags & 0x2008) {
                    return;
                }
                advance_actor_pending_action(action, context, sprite_in, actor_in);
                return;
            }
            if ((has_pending_actor_or_turn_action(actor_in) << 16) != 0) {
                return;
            }
            actor_flags = actor_in->flags1C;
            if (actor_flags & 0x100) {
                begin_pushed_actor_move(action, context, sprite_in, actor_in);
                return;
            }
            if (actor_flags & 0x80000) {
                begin_actor_move_to_target_facing(action, context, sprite_in, actor_in);
                update_block_parent_motion_slot_c(action, context, sprite_in, (CL_CCB000_80173A38_S_80173A38_2 *)actor_in);
                return;
            }
            if (actor_in->pending_turn_updates == 0) {
                return;
            }
            if ((has_pending_actor_or_turn_action(actor_in) << 16) != 0) {
                if ((check_entity_relation(actor_in,
                        NODE_BODY(primary_actor_record->previous_actor_header)) << 16) != 0) {
                    return;
                }
            }
            update_actor_status_and_mp(actor_in);
            on_actor_status_updated(actor_in);
            do {
            if ((get_entity_effect_value(actor_in, STATUS_SLEEP) << 16) != 0) {
                s8 coordinate = ((CL_CCB000_8017339C_S_80173D4C_1 *)sprite_in)->unk_26;
                TileObject *origin = &reference_tile_object;
                s32 probe_result;

                if ((coordinate != origin->room_index) || (coordinate < 0)) {
                    probe_result = get_tile_chebyshev_distance(origin, sprite_in);
                    actor_to_check = actor_in;
                    if (probe_result >= 2) {
                        break;
                    }
                    if (!(generate_random_value(actor_in) & 7)) {
                        clear_slots_of_type(actor_in, STATUS_SLEEP);
                    }
                } else {
                    if (!(generate_random_value(origin) & 7)) {
                        clear_slots_of_type(actor_in, STATUS_SLEEP);
                    }
                }
            }

            actor_to_check = actor_in;
            } while (0);

            if ((get_entity_effect_value(actor_to_check, STATUS_SLEEP) << 16) != 0) {
                return;
            }

            sprite_in->frameTable = ccb000_status_frames;
            select_sprite_entry(sprite_in,
                ccb000_status_frames[((g_game_work.view.camera_rotation.parts.viewAngle + actor_in->facing + 0x100) >> 9) & 7],
                0);
            if (sprite_in->flags & 0x8000) {
                ((CL_CCB000_8017339C_S_80173D4C_0 *)action)->unk_8C = dispatch_block_turn_actions_slot_c;
                return;
            }
            g_dungeon_status.activity_counts.parts.pending_action_count++;

            ((CL_CCB000_8017339C_S_80173D4C_0 *)action)->unk_9B++;
            return;
        }
        sprite_in->frameTable = ccb000_status_frames;
        select_sprite_entry(sprite_in,
            ccb000_status_frames[((g_game_work.view.camera_rotation.parts.viewAngle + actor_in->facing + 0x100) >> 9) & 7],
            0);
        if (sprite_in->flags & 0x8000) {
            ((CL_CCB000_8017339C_S_80173D4C_0 *)action)->unk_8C = dispatch_block_turn_actions_slot_c;
            return;
        }
        g_dungeon_status.activity_counts.parts.pending_action_count++;

        ((CL_CCB000_8017339C_S_80173D4C_0 *)action)->unk_9B++;
        return;

    case 2:
        if (!(sprite_in->flags & 0xE000)) {
            return;
        }
        g_dungeon_status.activity_counts.parts.pending_action_count--;

        ((CL_CCB000_8017339C_S_80173D4C_0 *)action)->unk_8C = dispatch_block_turn_actions_slot_c;

        return;
    }
}

/* Waits for actor MP to recover while servicing forced actions, then restores its regular animation
   and behavior. */
void wait_block_mp_recovery_slot_c(void *actor_in, ObjectPosition *position, SpriteFrameState *target, ActorRecord *entity_in)
{
    ActorRecord *entity = entity_in;
    s32 state;
    s32 entity_flags;
    s32 direction;
    DungeonGlobalStatus *shared_state;
    state = ((CL_CCB000_8017372C_S_801740DC_0 *)actor_in)->unk_9B;
    switch (state) {
    case 0:
    if (!(target->flags & 0xE000)) {
        return;
    }
    {
        DungeonGlobalStatus *shared_counter;

        shared_counter = &g_dungeon_status;
        shared_counter->activity_counts.parts.pending_action_count--;
    }
    target->frameTable = ccb000_frame_set_1;
    direction = (g_game_work.view.camera_rotation.parts.viewAngle + entity->facing + 0x100) >> 9;
    select_sprite_entry(target, ccb000_frame_set_1[direction & 7], 0);
    ((CL_CCB000_8017372C_S_801740DC_0 *)actor_in)->unk_9B++;
    return;

    case 1:
    if (entity->mp != 0) {
        DungeonGlobalStatus *shared_counter;

        target->frameTable = ccb000_status_frames;
        direction = (g_game_work.view.camera_rotation.parts.viewAngle + entity->facing + 0x100) >> 9;
        select_sprite_entry(target, ccb000_status_frames[direction & 7], 0);
        shared_counter = &g_dungeon_status;
        shared_counter->activity_counts.parts.pending_action_count++;
        ((CL_CCB000_8017372C_S_801740DC_0 *)actor_in)->unk_9B++;
        return;
    } else {
        shared_state = &g_dungeon_status;
        if (shared_state->flags & 0x1000) {
            return;
        }
        if (entity->hp_delta != 0) {
            if (begin_ready_actor_directional_action(actor_in, position, target, 0) != 0) {
                return;
            }
        }
        if ((has_pending_actor_or_turn_action(entity) << 16) != 0) {
            return;
        }
        entity_flags = entity->flags1C;
        if (entity_flags & 0x100) {
            begin_pushed_actor_move(actor_in, position, target, entity);
            return;
        }
        if (entity_flags & 0x80000) {
            begin_actor_move_to_target_facing(actor_in, position, target, entity);
            update_block_parent_motion_slot_c(actor_in, position, target, entity);
            return;
        }
        if (entity->pending_turn_updates == 0) {
            return;
        }
        if ((has_pending_actor_or_turn_action(entity) << 16) != 0) {
            if ((check_entity_relation(entity,
                    NODE_BODY(primary_actor_record->previous_actor_header)) << 16) != 0) {
                return;
            }
            update_actor_status_and_mp(entity);
        } else {
            update_actor_status_and_mp(entity);
        }
        on_actor_status_updated(entity);
        if (entity->mp == 0) {
            return;
        }
        target->frameTable = ccb000_status_frames;
        direction = (g_game_work.view.camera_rotation.parts.viewAngle + entity->facing + 0x100) >> 9;
        select_sprite_entry(target, ccb000_status_frames[direction & 7], 0);
        shared_state->activity_counts.parts.pending_action_count++;
    }
    ((CL_CCB000_8017372C_S_801740DC_0 *)actor_in)->unk_9B++;
    return;

    case 2:
    if (!(target->flags & 0xE000)) {
        return;
    }
    {
        DungeonGlobalStatus *shared_counter;

        shared_counter = &g_dungeon_status;
        shared_counter->activity_counts.parts.pending_action_count--;
    }
    ((CL_CCB000_8017372C_S_801740DC_0 *)actor_in)->unk_8C = dispatch_block_turn_actions_slot_c;

    return;
    default:
        return;
    }
}

/*
 * Installs the turn-action dispatcher after parent motion and a positive signed floor-trap check;
 * during motion, restores the local direction frames when alternate frames are active and flags
 * 0x208 are clear.
 */
void update_block_parent_motion_slot_c(S_80173A38_0 *state, ObjectPosition *position, SpriteFrameState *sprite, CL_CCB000_80173A38_S_80173A38_2 *actor) {
    if (update_actor_transform_from_parent(state,position,sprite,actor) != 0) {
        if ((check_actor_floor_trap(sprite, actor) << 0x10) > 0) {
            state->CL_CCB000_80173A38_unk_8C = dispatch_block_turn_actions_slot_c;
        }
    } else if ((sprite->frameTable == ccb000_frame_set_1) && !(actor->unk_1C & 0x208)) {
        sprite->frameTable = block_slot_c_frame_set_2;
        select_sprite_entry(sprite, *((((s32) (g_game_work.view.camera_rotation.parts.viewAngle + actor->unk_2A + 0x100) >> 9) & 7) + block_slot_c_frame_set_2), 0);
    }
}

/*
 * Installs the local turn-action dispatcher after thrown travel completes and the signed
 * floor-trap check returns positive.
 */
void finish_block_thrown_travel_slot_c(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if ((update_thrown_actor_travel(body, position, sprite, actor) != 0) && ((check_actor_floor_trap(sprite, actor) << 0x10) > 0)) {
        body->unk_8C.address = &dispatch_block_turn_actions_slot_c;
    }
}

/*
 * Runs interpolate_actor_to_terrain_tile and installs dispatch_block_turn_actions_slot_c when it
 * returns nonzero.
 */
void finish_block_terrain_move_slot_c(ActorRecord *state,ObjectPosition *position,SpriteFrameState *render_state,ActorRecord *entity) {
    if (interpolate_actor_to_terrain_tile(state,position,render_state,entity) != 0) {
        state->unk_8C.run = dispatch_block_turn_actions_slot_c;
    }
}

/*
 * Runs update_spinning_actor_fall and installs dispatch_block_turn_actions_slot_c when it returns
 * nonzero.
 */
void finish_block_spinning_fall_slot_c(ActorRecord *state,ObjectPosition *position,SpriteFrameState *render_state,ActorRecord *entity) {
    if (update_spinning_actor_fall(state,position,render_state,entity) != 0) {
        state->unk_8C.run = dispatch_block_turn_actions_slot_c;
    }
}

/* Runs update_actor_fade_in and installs dispatch_block_turn_actions_slot_c when it returns nonzero. */
void finish_block_fade_in_slot_c(ActorRecord *state,ObjectPosition *position,SpriteFrameState *render_state,ActorRecord *entity) {
    if (update_actor_fade_in(state,position,render_state) != 0) {
        state->unk_8C.run = dispatch_block_turn_actions_slot_c;
    }
}

/* Spins a sprite and scales its RGB values by the remaining lifetime, removing it when the timer expires. */
void spin_and_fade_gray_sprite_slot_c(GrayFadeSpriteBody *effect, s32 unused, SpriteFrameState *sprite)
{
    u16 ticks_left;

    sprite->angle_z += 0x320;
    sprite->color.c.r =
        (effect->base_r * effect->ticks_left) / 5;
    sprite->color.c.g =
        (effect->base_g * effect->ticks_left) / 5;
    sprite->color.c.b =
        (effect->base_b * effect->ticks_left) / 5;

    ticks_left = effect->ticks_left - 1;
    effect->ticks_left = ticks_left;
    if ((ticks_left << 16) <= 0) {
        ObjectFlagBlock *global_flags = &object_flag_block;

        NODE_HEADER(effect)->flags |= NODE_REMOVE;
        global_flags->flags |= 0x8000;
    }
}

/* Creates a randomly rotated gray sprite with the requested scale and a five-update fade. */
void create_gray_fading_sprite_slot_c(void *unused_context, ObjectPosition *source_pos, SpriteFrameState *unused_value, s16 scale)
{
    ObjectNodeHeader *effect;
    GrayFadeSpriteBody *effect_part;
    SpriteFrameState *effect_data;
    ObjectPosition *effect_pos;

    effect = allocate_flagged_object_node(0x212);
    if (effect != 0) {
        effect_part = NODE_BODY(effect);
        effect_part->ticks_left = 5;
        (effect->update_callback) = spin_and_fade_gray_sprite_slot_c;
        register_node(effect, project_sprite_chain);
        effect_data = effect->sprite;
        effect_data->tpage_abr = 0x60;
        effect_data->flags |= 0xC;
        effect_pos = effect->position;
        effect_pos->x.w.i = source_pos->x.w.i;
        effect_pos->y.w.i = source_pos->y.w.i;
        effect_pos->z.w.i = source_pos->z.w.i - 0x28;
        effect_data = effect->sprite;
        effect_data->depth_bias = 6;
        effect_data->scale_y = scale;
        effect_data->scale_x = scale;
        effect_part->base_g = 0x30;
        effect_part->base_b = 0x30;
        effect_part->base_r = 0x30;
        effect_data->color.c.b = 0x30;
        effect_data->color.c.g = 0x30;
        effect_data->color.c.r = 0x30;
        effect_data->angle_z = rand() & 0xFFF;
        (*(CL_CCB000_80173CFC_Copy12 *)((u8 *)effect + 0x9A)) = (*(CL_CCB000_80173CFC_Copy12 *)(block_slot_c_gray_sprite_source + 0));
        effect_data->source = (u8 *)effect + 0x9A;
    }
}

/* Transforms four colored vertices and queues a visible shaded quad with the requested depth bias. */
void draw_shaded_effect_quad_slot_c(RadialBandSegment *quad, ObjectPosition *position, SpriteFrameState *render_info, s16 depth_bias)
{
    ShadedQuadScratch *scratch = SHADED_QUAD_SCRATCH;
    DR_MODE *mode;
    POLY_G4 *packet;
    u8 *texture;
    s32 ot_index;
    u16 render_flags;
    u8 texture_flags;
    GameWork *render_state_ptr = &g_game_work;
    MATRIX current_matrix;

    scratch->ordering_table = &g_game_work.draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE];
    scratch->local_matrix.t[0] = position->x.w.i;
    scratch->local_matrix.t[1] = position->y.w.i;
    scratch->local_matrix.t[2] = position->z.w.i;
    render_info->flags |= 0x8000;

    PushMatrix();

    scratch->scale.vz = 0x2000;
    scratch->scale.vy = 0x2000;
    scratch->scale.vx = 0x2000;
    scratch->angles.vx = render_info->angle_x;
    scratch->angles.vz = render_info->angle_z;
    scratch->angles.vy = render_info->angle_y;
    RotMatrix(&scratch->angles, &scratch->local_matrix);
    ReadRotMatrix(&current_matrix);
    CompMatrix(&current_matrix, &scratch->local_matrix, &scratch->composed_matrix);
    ScaleMatrix(&scratch->composed_matrix, &scratch->scale);
    SetTransMatrix(&scratch->composed_matrix);
    SetRotMatrix(&scratch->composed_matrix);

    texture = render_info->source;
    scratch->render_flags = render_info->flags;
    mode = g_game_work.draw_buffer->packetCursor;
    g_game_work.draw_buffer->packetCursor = mode + 1;
    SetDrawMode(mode, 0, 0, GetTPage(0, 0, 0, 0), 0);

    mode->tag = (mode->tag & 0xFF000000) |
        (g_game_work.draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE] & 0x00FFFFFF);
    g_game_work.draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE] =
        (g_game_work.draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE] & 0xFF000000) |
        ((u32)mode & 0x00FFFFFF);

    {
        GpuContext *render_state = g_game_work.draw_buffer;
        packet = render_state->packetCursor;
        render_state->packetCursor = packet + 1;
    }

    scratch->vertices[0].vx = quad->vertices[0].x;
    scratch->vertices[1].vx = quad->vertices[1].x;
    scratch->vertices[2].vx = quad->vertices[2].x;
    scratch->vertices[3].vx = quad->vertices[3].x;
    scratch->vertices[0].vy = quad->vertices[0].y;
    scratch->vertices[1].vy = quad->vertices[1].y;
    scratch->vertices[2].vy = quad->vertices[2].y;
    scratch->vertices[3].vy = quad->vertices[3].y;
    scratch->vertices[0].vz = quad->vertices[0].z;
    scratch->vertices[1].vz = quad->vertices[1].z;
    scratch->vertices[2].vz = quad->vertices[2].z;
    scratch->vertices[3].vz = quad->vertices[3].z;

    ot_index = RotAverage4(&scratch->vertices[0], &scratch->vertices[1],
                             &scratch->vertices[2], &scratch->vertices[3],
                             (s32 *)&packet->x0, (s32 *)&packet->x1,
                             (s32 *)&packet->x2, (s32 *)&packet->x3,
                             &scratch->depth_cue, &scratch->gte_flag) - depth_bias - 6;
    scratch->ot_index = ot_index;

    if ((u32)ot_index < 0x1E0) {
        if ((((u16)(packet->x0 + 0x20) < 0x181) &&
             ((u16)(packet->y0 + 0x20) < 0x121)) |
            (((u16)(packet->x1 + 0x20) < 0x181) &&
             ((u16)(packet->y1 + 0x20) < 0x121)) |
            (((u16)(packet->x2 + 0x20) < 0x181) &&
             ((u16)(packet->y2 + 0x20) < 0x121)) |
            (((u16)(packet->x3 + 0x20) < 0x181) &&
             ((u16)(packet->y3 + 0x20) < 0x121))) {
            render_info->flags &= 0x7FFF;
            texture_flags = texture[1];
            render_info->color.c.code = texture_flags;
            render_flags = scratch->render_flags;
            if (render_flags & 8) {
                render_info->color.c.code = (render_flags & 4) ?
                    (texture_flags | 2) : (texture_flags & 0xFD);
            }

            /* BYTES: Each loaded vertex color is written together with its command or padding byte. Separate members generate four byte stores. */
            *(u32 *)&packet->red0 = quad->vertex_colors[0].word;
            /* BYTES: Each loaded vertex color is written together with its command or padding byte. Separate members generate four byte stores. */
            *(u32 *)&packet->red1 = quad->vertex_colors[1].word;
            /* BYTES: Each loaded vertex color is written together with its command or padding byte. Separate members generate four byte stores. */
            *(u32 *)&packet->red2 = quad->vertex_colors[2].word;
            /* BYTES: Each loaded vertex color is written together with its command or padding byte. Separate members generate four byte stores. */
            *(u32 *)&packet->red3 = quad->vertex_colors[3].word;
            SetPolyG4(packet);
            packet->code |= 2;

            packet->tag = (packet->tag & 0xFF000000) |
                (scratch->ordering_table[scratch->ot_index] & 0x00FFFFFF);
            scratch->ordering_table[scratch->ot_index] =
                (scratch->ordering_table[scratch->ot_index] & 0xFF000000) |
                ((u32)packet & 0x00FFFFFF);

            mode = render_state_ptr->draw_buffer->packetCursor;
            render_state_ptr->draw_buffer->packetCursor = mode + 1;
            SetDrawMode(mode, 0, 0, GetTPage(0, 1, 0, 0), 0);
            mode->tag = (mode->tag & 0xFF000000) |
                (scratch->ordering_table[scratch->ot_index] & 0x00FFFFFF);
            scratch->ordering_table[scratch->ot_index] =
                (scratch->ordering_table[scratch->ot_index] & 0xFF000000) |
                ((u32)mode & 0x00FFFFFF);
        }
    }

    PopMatrix();
}

/* Draws each effect in the linked list using its position and color records. */
s32 draw_linked_effect_quads_slot_c(void *point, ObjectPosition *position, SpriteFrameState *color) {
 ObjectNodeHeader *next;
 for (;;) {
  draw_shaded_effect_quad_slot_c(point,position,color,0);
  next=NODE_HEADER(point)->chain_next;
  point=NODE_BODY(next);
  if(next==0) break;
  position=next->position;
  color=next->sprite;
 }
 return 0;
}

/* Brightens and flashes a segmented effect, emits a sprite burst, then moves and fades the segments. */
void update_flashing_effect_segment_slot_c(RadialBandSegment *effect, ObjectPosition *position, SpriteFrameState *effect_param)
{
    s16 state;
    s16 life_left;
    s16 red;
    s16 burst_index;
    s32 division_magic;
    u16 age;
    u8 green;
    u8 blue;

    state = effect->phase;
    switch (state) {
    case 0:
        age = effect->age + 1;
        effect->age = age;
        if ((s16)age >= effect->fade_in_delay) {
            division_magic = 0x2AAA0000;
            if ((s16)age - effect->fade_in_delay < 7) {
                division_magic = 0x2AAAAAAB;
                red = (effect->base_r * ((s16)age - effect->fade_in_delay)) / 6;
                effect->vertex_colors[3].c.r = red;
                effect->vertex_colors[2].c.r = red;
                effect->vertex_colors[1].c.r = red;
                effect->vertex_colors[0].c.r = red;
                green = (effect->base_g * (effect->age - effect->fade_in_delay)) / 6;
                effect->vertex_colors[3].c.g = green;
                effect->vertex_colors[2].c.g = green;
                effect->vertex_colors[1].c.g = green;
                effect->vertex_colors[0].c.g = green;
                blue = (effect->base_b * (effect->age - effect->fade_in_delay)) / 6;
                effect->vertex_colors[3].c.b = blue;
                effect->vertex_colors[2].c.b = blue;
                effect->vertex_colors[1].c.b = blue;
                effect->vertex_colors[0].c.b = blue;
            }
        }
        if (effect->age >= 0x22) {
            effect->phase = effect->phase + 1;
        }
        break;
    case 1:
        if (effect->segment < 4) {
            age = effect->age + 1;
            effect->age = age;
            if ((s16)age + effect->segment == 0x2D) {
                effect->vertex_colors[3].c.b = 0x80;
                effect->vertex_colors[2].c.b = 0x80;
                effect->vertex_colors[1].c.b = 0x80;
                effect->vertex_colors[0].c.b = 0x80;
                effect->vertex_colors[3].c.g = 0x80;
                effect->vertex_colors[2].c.g = 0x80;
                effect->vertex_colors[1].c.g = 0x80;
                effect->vertex_colors[0].c.g = 0x80;
                effect->vertex_colors[3].c.r = 0x80;
                effect->vertex_colors[2].c.r = 0x80;
                effect->vertex_colors[1].c.r = 0x80;
                effect->vertex_colors[0].c.r = 0x80;
            } else {
                u8 base_red = effect->base_r;
                u8 base_green = effect->base_g;
                u8 base_blue = effect->base_b;
                effect->vertex_colors[3].c.r = base_red;
                effect->vertex_colors[2].c.r = base_red;
                effect->vertex_colors[1].c.r = base_red;
                effect->vertex_colors[0].c.r = base_red;
                effect->vertex_colors[3].c.g = base_green;
                effect->vertex_colors[2].c.g = base_green;
                effect->vertex_colors[1].c.g = base_green;
                effect->vertex_colors[0].c.g = base_green;
                effect->vertex_colors[3].c.b = base_blue;
                effect->vertex_colors[2].c.b = base_blue;
                effect->vertex_colors[1].c.b = base_blue;
                effect->vertex_colors[0].c.b = base_blue;
            }
        }

        if (effect->ticks_left < 0x0C) {
            effect->phase = effect->phase + 1;
            effect->velocity_x = (effect->vertices[0].x + effect->vertices[3].x) << 15;
            effect->velocity_y = (effect->vertices[0].y + effect->vertices[3].y) << 15;
            effect->velocity_z = (effect->vertices[0].z + effect->vertices[3].z + 0x40) << 15;
            if (effect->segment == 0) {
                burst_index = 1;
                do {
                    create_gray_fading_sprite_slot_c(effect, position, effect_param, (burst_index << 26) >> 16);
                    burst_index++;
                } while (burst_index < 8);
            }
        }
        break;
    case 2:
        blue = (effect->base_r * effect->ticks_left) / 10;
        effect->vertex_colors[3].c.b = blue;
        effect->vertex_colors[2].c.b = blue;
        effect->vertex_colors[1].c.b = blue;
        effect->vertex_colors[0].c.b = blue;
        effect->vertex_colors[3].c.g = blue;
        effect->vertex_colors[2].c.g = blue;
        effect->vertex_colors[1].c.g = blue;
        effect->vertex_colors[0].c.g = blue;
        effect->vertex_colors[3].c.r = blue;
        effect->vertex_colors[2].c.r = blue;
        effect->vertex_colors[1].c.r = blue;
        effect->vertex_colors[0].c.r = blue;
        position->x.v += effect->velocity_x;
        position->y.v += effect->velocity_y;
        position->z.v += effect->velocity_z;
        break;
    }

    life_left = effect->ticks_left - 1;
    effect->ticks_left = life_left;
    if ((life_left << 16) <= 0) {
        NODE_HEADER(effect)->flags |= 0x8000;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}

/* Creates three rings of eight shaded effect segments with staggered brightness timing. */
void create_segmented_effect_rings_slot_c(CL_CCB000_80174724_S_80C96F24_0 *owner, ObjectPosition *origin, SpriteFrameState *entity) {
    u16 band;
    register s32 shade_offset;

    owner->unk_A4 = 0;
    band = 0;

    do {
        s32 band_index;
        s16 segment;

        {

            band_index = (s16)band;
            segment = 0;
        }
        shade_offset = band_index * 0x10;

        do {
            s16 end_radius = 0;
            s16 start_radius = 0;
            s32 last_band;
            ObjectNodeHeader *effect;

            if (band_index == 0) {
                start_radius = 0x18;
            }

            last_band = 2;
            if (band_index == 1) {
                start_radius = 0x18;
                end_radius = 0x18;
            }
            if (band_index == last_band) {
                start_radius = 0;
                end_radius = 0x18;
            }

            effect = allocate_flagged_object_node(0x12);
            if (effect != 0) {
                SpriteFrameState *render_state;
                RadialBandSegment *effect_data;
                ObjectPosition *position;
                s16 init_value;
                s16 angle_index;
                s32 start_angle;
                s32 end_angle;

                effect_data = NODE_BODY(effect);

                effect_data->ticks_left = 0x42;
                init_value = 0x17;
                effect_data->age = 0;
                effect_data->segment = segment;

                effect_data->fade_in_delay =
                    init_value - owner->unk_A4;
                effect->update_callback = update_flashing_effect_segment_slot_c;
                register_node(effect, draw_linked_effect_quads_slot_c);

                render_state = effect->sprite;
                render_state->tpage_abr = 0x20;
                render_state->flags |= 0x0C;

                {

                    position = effect->position;
                    position->x.v =
                        origin->x.v;
                    position->y.v =
                        origin->y.v;
                    position->z.v =
                        origin->z.v + 0x200000;
                }

                render_state = effect->sprite;
                render_state->scale_y = 0x1000;
                render_state->scale_x = 0x1000;
                render_state->color.c.b = 0x80;
                render_state->color.c.g = 0x80;
                render_state->color.c.r = 0x80;

                effect_data->base_r =
                    (rand() & 0x1F) + 0x10 + shade_offset;
                effect_data->base_g =
                    (rand() & 0x1F) + 0x10 + shade_offset;
                effect_data->base_b =
                    (rand() & 0x1F) + 0x10 + shade_offset;

                {
                    s32 segment_index = (s16)segment;

                    if ((segment_index == 1) || (segment_index == 6)) {
                        effect_data->base_r += 0x0A;
                        effect_data->base_g += 0x0A;
                        effect_data->base_b += 0x0A;
                    }
                }
                if (((s16)segment == 2) || ((s16)segment == 5)) {
                    effect_data->base_r += 0x14;
                    effect_data->base_g += 0x14;
                    effect_data->base_b += 0x14;
                }
                if ((u16)(segment - 3) < 2U) {
                    effect_data->base_r += 0x1E;
                    effect_data->base_g += 0x1E;
                    effect_data->base_b += 0x1E;
                }

                {
                    u8 *template_data;
                    template_data = block_slot_c_ring_segment_source;
                    *(CL_CCB000_80174724_Copy12 *)effect_data->sprite_source = *(CL_CCB000_80174724_Copy12 *)template_data;
                }

                {
                    s16 end_radius_copy;
                    void *render_data;
                    u32 trig_angle;
                    s32 trig_value;
                    s32 product;

                    angle_index = (s16)segment;
                    end_angle = (angle_index + 1) << 9;
                    trig_angle = end_angle;
                    render_data = effect_data->sprite_source;
                    render_state->source = render_data;

                    product = start_radius * rcos(trig_angle);
                    start_angle = angle_index << 9;
                    last_band = product >> 12;
                    effect_data->vertices[0].x = last_band;
                    product = start_radius * rcos(start_angle);
                    last_band = product >> 12;
                    effect_data->vertices[1].x = last_band;
                    trig_value = rcos(end_angle);
                    end_radius_copy = end_radius;
                    product = end_radius_copy * trig_value;
                    last_band = product >> 12;
                    effect_data->vertices[2].x = last_band;
                    product = end_radius_copy * rcos(start_angle);
                    last_band = product >> 12;
                    effect_data->vertices[3].x = last_band;
                    product = start_radius * rsin(end_angle);
                    last_band = product >> 12;
                    effect_data->vertices[0].y = last_band;
                    product = start_radius * rsin(start_angle);
                    last_band = product >> 12;
                    effect_data->vertices[1].y = last_band;
                    product = end_radius_copy * rsin(end_angle);
                    last_band = product >> 12;
                    effect_data->vertices[2].y = last_band;
                    product = end_radius_copy * rsin(start_angle);
                    last_band = product >> 12;
                    effect_data->vertices[3].y = last_band;
                }

                {
                    s32 last_band_z;
                    s16 end_z = 0;
                    s16 start_z = end_z;

                    if (band_index == 0) {
                        start_z = -0x14;
                    }

                    last_band_z = 2;
                    if (band_index == 1) {
                        start_z = -0x2E;
                        end_z = -0x14;
                    }
                    if (band_index == last_band_z) {
                        start_z = -0x42;
                        end_z = -0x2E;
                    }
                    effect_data->vertices[1].z = start_z;
                    effect_data->vertices[0].z = start_z;
                    effect_data->vertices[3].z = end_z;
                    effect_data->vertices[2].z = end_z;
                }
            }

            {
                s32 segment_step;
                u16 effect_count;

                segment++;
                segment_step = segment;
                effect_count = owner->unk_A4;
                segment_step = segment_step < 8;
                effect_count++;
                owner->unk_A4 = effect_count;
                if (segment_step) {
                    continue;
                }
                break;
            }
        } while (1);

        {
            s16 next_band;

            next_band = (s16)(band + 1);
            band = (u16)next_band;
            if (next_band >= 3) {
                break;
            }
        }
    } while (1);
}

/* Starts action 23 once pending dungeon activity allows it, clearing the actor movement and turn state. */
void begin_block_action_23_slot_c(S_80174B3C_1 *state, ObjectPosition *unused_position, void *unused_render_state, ActorRecord *entity) {
    entity->movement_queue_state = entity->movement_queue_state & 0x7F;
    state->CL_CCB000_80174B3C_handler = begin_block_action_23_slot_c;
    state->action = 0x17;
    state->action_tick = 0;
    entity->pending_turn_updates = 0;
    if (!(g_dungeon_status.flags & 0x2000) && ((has_pending_dungeon_activity(entity) << 0x10) == 0)) {
        state->CL_CCB000_80174B3C_handler = NULL;
        state->action = 0x17;
        state->action_tick = 0;
        actor_action_reset_value = 0;
        g_dungeon_status.activity_counts.parts.pending_action_count = (u16) (((CL_CCB000_80174B3C_S_80174B3C_2 *)(&g_dungeon_status))->unk_0A + 1);
    }
}

/* Waits for sprite animation to finish, then restores the scene tint over 16 updates and removes the
   effect. */
void restore_scene_tint_slot_c(MonsterTintTransition *task, ObjectPosition *context, SpriteFrameState *input)
{
    s16 frames_left;
    GameWork *fade_state = &g_game_work;

    if (task->phase == 0) {
        block_slot_c_replacement_source_word = *(s32 *)&input->source;
        advance_sprite_animation_and_textures(input);
        if (input->flags & 0xE000) {
            unlink_node(NODE_HEADER(task));
            task->ticks = 0x10;
            task->phase++;
            return;
        }
    } else {
        fade_state->view.tint.parts.tint_r = (u8)(fade_state->view.tint.parts.tint_r +
            ((s32)(0x80 - fade_state->view.tint.parts.tint_r) / task->ticks));
        fade_state->view.tint.parts.tint_g = (u8)(fade_state->view.tint.parts.tint_g +
            ((s32)(0x80 - fade_state->view.tint.parts.tint_g) / task->ticks));
        fade_state->view.tint.parts.tint_b = (u8)(fade_state->view.tint.parts.tint_b +
            ((s32)(0x80 - fade_state->view.tint.parts.tint_b) / task->ticks));

        frames_left = task->ticks - 1;
        task->ticks = frames_left;
        if (frames_left <= 0) {
            NODE_HEADER(task)->flags |= NODE_REMOVE;
            object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        }
    }
}

/* Coordinates actor replacement with CD loads, scene tint, segmented visuals, and actor-list updates. */
void update_block_replacement_slot_c(CL_CCB000_80174D14_S_80C97514_0 *state, ObjectPosition *position, SpriteFrameState *entity, ActorRecord *actor) {
    s16 direction;
    u16 fade_ticks;
    u16 finish_ticks;
    u16 previous_ticks;
    u8 status;
    u8 next_state;
    ActorEffectColor *target_color;    void *effect_data;
    GameWork *scene_color = &g_game_work;
    CL_CCB000_80174D14_S_80C97514_7 *render_obj;
    CL_CCB000_80174D14_S_80C97514_5 *effect;
    SpriteFrameState *effect_sprite;
    void *new_model;
    void *model;

    status = state->phase;
    switch (status) {
    case 0:
        next_state = state->phase + 1;
        state->phase = next_state;
        return;
    case 1:
        run_cd_image_commands(&block_slot_c_image_commands, &block_slot_c_image_load_done, 0);
        state->unk_A4 = 0;
        state->phase = (u8) (state->phase + 1);
        actor->unk_8A = (u16) actor->facing;
    case 2:
        direction = ((s32) (g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100)
            >> 9) & 7;
        if ((*&block_slot_c_image_load_done) == 0 || direction != 2) {
            if (direction == 2) {
                return;
            }
            actor->facing = actor->facing + 0x200;
            return;
        }

        run_cd_image_commands(&block_slot_c_image_commands, &block_slot_c_image_load_done, 1);
        sound_set_cd_cue_parameters(0, cd_cue_base, 0x04000AD4, 0x05000CC4);
        Control_CD(0x15, read_stream_cue_start_offset(), NULL);
        (*(s8 *)&block_slot_c_effect_load_done) = 0;
        Control_CD(0xFF, &resource_completion_callback_address, &block_slot_c_effect_load_done);
        select_nearby_target_and_initialize_slot(NODE_HEADER(actor), position, 8, 0x300);
        state->timer = 0x10U;
        state->phase = (u8) (state->phase + 1);
        create_segmented_effect_rings_slot_c((CL_CCB000_80174724_S_80C96F24_0 *)state, position, entity);
    case 3:
        previous_ticks = state->timer;
        fade_ticks = previous_ticks - 1;
        state->timer = fade_ticks;
        if ((fade_ticks << 0x10) <= 0) {
            status = ((CL_CCB000_80174D14_S_80C97514_2 *)(&block_slot_c_effect_load_done))->unk_00;
            state->timer = previous_ticks;
            if (status == 0) {
                return;
            }
            state->phase = (u8) (state->phase + 1);
            play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
            return;
        }
        target_color = actor_effect_color_targets[lookup_masked_byte_table(actor)];
        scene_color->view.tint.parts.tint_r = (u8) (scene_color->view.tint.parts.tint_r + ((s32) (target_color->r
            - scene_color->view.tint.parts.tint_r) / (s16) state->timer));
        scene_color->view.tint.parts.tint_g = (u8) (scene_color->view.tint.parts.tint_g + ((s32) (target_color->g
            - scene_color->view.tint.parts.tint_g) / (s16) state->timer));
        scene_color->view.tint.parts.tint_b = (u8) (scene_color->view.tint.parts.tint_b + ((s32) (target_color->b
            - scene_color->view.tint.parts.tint_b) / (s16) state->timer));
        return;
    case 4:
    {
        s32 effect_type;
        s16 effect_index;

        effect = allocate_flagged_object_node(0x12);
        if (effect == NULL) {
            return;
        }
        effect->header.update_callback = restore_scene_tint_slot_c;
        register_node(&effect->header, project_sprite_chain);
        state->unk_AC = effect;
        effect->header.position->x.v = (s32) position->x.v;
        effect->header.position->y.v = (s32) position->y.v;
        effect->header.position->z.v = (s32) position->z.v;
        effect_sprite = effect->header.sprite;
        effect_sprite->scale_y = 0x1000;
        effect_sprite->scale_x = 0x1000;
        effect_sprite->color.word = 0x808080;
        effect_type = lookup_masked_byte_table(actor) - 1;
        effect_index = effect_type;
        if ((effect_type << 0x10) < 0) {
            effect_index = rand() % 3;
        }
        effect_data = (*((s32 *)&block_slot_c_replacement_effect_offsets + (s16) effect_index) + (u8 *)&dungeon_resource_buffer);
        select_record_entry_and_value(effect_sprite, effect_data, 0);
        entity->flags = (u16) (entity->flags | 0x80);
        state->timer = 0U;
        next_state = state->phase + 1;
        state->phase = next_state;
        return;
    }
    case 5:
        render_obj = state->unk_AC;
        render_obj = render_obj->unk_0C.u;
        if (render_obj->unk_14 & 0xE000) {
            state->phase = (u8) (state->phase + 1);
        }
    case 6:
        if (state->phase != 6) {
            return;
        }
        if (create_status_linked_render_effect(position, block_slot_c_replacement_source_word, block_slot_c_linked_effect_initial_state, &staged_spawn_count) == 0) {
            return;
        }
        state->timer = 0x10U;
        state->phase = (u8) (state->phase + 1);
        decrement_monster_entry_count(actor->species, 3);
        update_map_cell_flags_with_item_limit(entity->tile_x, entity->tile_y, 0x300);
        unlink_entity_node((struct EntityLinkNode *)actor);
        render_obj = (CL_CCB000_80174D14_S_80C97514_7 *)NODE_HEADER(actor);
        render_obj->unk_10 = (s32) (render_obj->unk_10 | 0x80000000);
        return;
    case 7:
        new_model = advance_staged_entity_load(entity, actor);
        actor->target = new_model;
        if (new_model == NULL) {
            return;
        }
        state->timer = 0x10U;
        state->phase = (u8) (state->phase + 1);
        ((CL_CCB000_80174D14_S_80C97514_15 *)(actor->target))->unk_2A =
            (u16) actor->facing;
        model = actor->target;
        render_obj = ((CL_CCB000_80174D14_S_80C97514_9_pre *)model)[-1].unk_00;
        select_indirect_table_entry(render_obj, render_obj->unk_2C[((s32) (g_game_work.view.camera_rotation.parts.viewAngle
            + (s16) ((CL_CCB000_80174D14_S_80C97514_9 *)model)->unk_2A + 0x100) >> 9) & 7], render_obj->unk_04);
        render_obj->unk_14 = (u16) (render_obj->unk_14 & 0xFFFE);
    case 8:
        finish_ticks = state->timer - 1;
        state->timer = finish_ticks;
        if ((finish_ticks << 0x10) > 0) {
            return;
        }
        ((CL_CCB000_80174D14_S_80C97514_15 *)(actor->target))->unk_2A = (u16) actor->unk_8A;
        ((CL_CCB000_80174D14_S_80C97514_0_pre *)state)[-1].unk_00 = (u16) (((CL_CCB000_80174D14_S_80C97514_0_pre *)state)[-1].unk_00 | 0x8000);
        (*&object_flag_block.flags) = (s32) (object_flag_block.flags | OBJECT_REMOVE_PENDING);
        g_dungeon_status.activity_counts.parts.pending_action_count = (u16) (((u16)g_dungeon_status.activity_counts.parts.pending_action_count) - 1);
        actor->pending_turn_updates = 0;
        return;
    }
}

/*
 * Runs resolve_actor_floor_trap_once and installs dispatch_block_turn_actions_slot_c when it
 * returns positive.
 */
void finish_block_floor_trap_slot_c(ActorRecord *state,ObjectPosition *position,SpriteFrameState *sprite,ActorRecord *entity) {
 if(resolve_actor_floor_trap_once(state,position,sprite,entity) > 0)
  state->unk_8C.address = dispatch_block_turn_actions_slot_c;
}

/*
 * Runs propagate_actor_action_flag and installs dispatch_block_turn_actions_slot_c when it returns
 * nonzero.
 */
void finish_block_action_flag_slot_c(ActorRecord *state,ObjectPosition *position,SpriteFrameState *sprite,ActorRecord *entity) {
 if(propagate_actor_action_flag(state,position,sprite,entity) != 0)
  state->unk_8C.address = dispatch_block_turn_actions_slot_c;
}
