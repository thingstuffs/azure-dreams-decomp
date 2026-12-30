#include "shared/dungeon_item_entries.h"
#include "shared/dungeon_effect_status.h"
#include "dungeon/player.h"
#include "shared/object_flags.h"
#include "shared/actor_property_flags.h"
#include "shared/dungeon_floor.h"
/* Picks a dungeon spawn tile, and loads the actor that replaces another and gives it the other's familiar slot. */
#include "dungeon/actor/entity_spawn_load.h"
#include "sdk/memory.h"
#include "dungeon/item.h"
#include "dungeon/actor.h"
#include "engine/scene.h"
#include "slus.h"
#include "dungeon/level.h"
#include "engine/texture.h"
#include "engine/util.h"
#include "engine/cd_commands.h"
#include "dungeon/player/familiar_record.h"
#include "engine/entity.h"
#include "dungeon/level/generation_cell.h"

/* Tries random free room tiles, then scans the floor, falling back to valid input coordinates or (1, 1). */
s16 select_dungeon_spawn_tile(u8 *x_out, u8 *y_out) {
    u16 tile;
    s16 areaIndex;
    s16 x;
    s16 y;
    s32 attempts;
    s32 result;
    DungeonFloorGenerationState *limits;

    attempts = 0x100;
    limits = &floor_generation_state;
    do {
        areaIndex = (u16)generate_random_value() % limits->room_count;
        if (dungeon_rooms[areaIndex].active != ROOM_INACTIVE) {
            x = (u32)(generate_random_value() & 0xFFFF) % dungeon_rooms[areaIndex].w;
            y = (u32)(generate_random_value() & 0xFFFF) % dungeon_rooms[areaIndex].h;
            x += dungeon_rooms[areaIndex].x;
            y += dungeon_rooms[areaIndex].y;
            if (get_offset_map_cell_value_and_flags(x - 1, y, MAP_DIR_POS_X, &tile) != CELL_KIND_EMPTY) {
                if ((tile & TILE_NO_SPAWN_MASK) == 0) {
                    result = areaIndex;
                    *x_out = x;
                    *y_out = y;
                    return result;
                }
            }
        }
        attempts--;
    } while (attempts > 0);

    for (y = 1; y < DUNGEON_INTERIOR_END; y++) {
        for (x = 1; x < DUNGEON_INTERIOR_END; x++) {
            if (get_offset_map_cell_value_and_flags(x - 1, y, MAP_DIR_POS_X, &tile) != CELL_KIND_EMPTY) {
                if ((tile & TILE_NO_SPAWN_MASK) == 0) {
                    result = 0;
                    *x_out = x;
                    *y_out = y;
                    return result;
                }
            }
        }
    }

    if (*x_out >= 1 && *x_out <= 62) {
        if (*y_out >= 1 && *y_out <= 62) {
            result = 0;
            return result;
        }
    }
    *x_out = 1;
    *y_out = 1;
    result = 0;
    return result;
}

static __inline__ void copy_actor_element_flags(ActorRecord *dest, ActorRecord *source) {
    dest->creature.property_flags &= ~ACTOR_ELEMENT_MASK;
    dest->creature.state_flags &= ~ACTOR_ELEMENT_MASK;
    dest->creature.property_flags |= source->creature.property_flags & ACTOR_ELEMENT_MASK;
    dest->creature.state_flags |= source->creature.state_flags & ACTOR_ELEMENT_MASK;
}

/* Replaces a familiar in stages: loads the new monster, carries the state over through a temporary actor and updates
 * the player's familiar, item and town records. Always returns 0. */
ActorRecord *load_and_replace_actor(SpriteFrameState *unused_sprite, ActorRecord *entity) {
    DungeonGlobalStatus *status = &g_dungeon_status;
    s32 pending_actions = (s16)status->activity_counts.parts.pending_action_count;
    ActorRecord *action_source;
    s16 familiar_slot;
    s16 view_direction;
    MonsterResourceSlot *resource_slot;
    ObjectNodeHeader *saved_next_header;
    ObjectNodeHeader *saved_previous_header;
    s32 global_flags;
    ActorRecord *template_recipient;
    s32 load_kind;
    ActorRecord *spawned;
    ActorRecord *replacement;
    ObjectNodeHeader *spawned_node;
    SpriteFrameState *actor_sprite;
    ActorRecord *player;
    DungeonItemEntry *familiar_item;
    ActorRecord *state_dst;
    SpawnFunc spawn;
    u8 *frames;

    if (pending_actions != 1) {
        return NULL;
    }
    if (has_enough_available_nodes(8) == 0) {
        return NULL;
    }

    if (entity->creature.property_flags & ACTOR_PARTY_MEMBER) {
        switch (entity_load_phase) {
        case ENTITY_LOAD_BEGIN:
            if (read_sound_mode_blocking_status(SOUND_KIND_STREAM) != SOUND_STATUS_IDLE) {
                return NULL;
            }
            resource_slot = find_or_retain_sprite_resource_slot(entity->creature.species, MONSTER_SLOT_SUMMONED);
            if (resource_slot == NULL) {
                return NULL;
            }
            loaded_entity_sprite_resource = queue_cd_resource(entity->creature.species);
            load_monster_code_module(entity->creature.species, resource_slot, MONSTER_MODULE_QUEUE);
            entity_resource_read_complete = 0;
            Control_CD(CD_QUEUE_CALLBACK, set_byte_one, &entity_resource_read_complete);
            entity_load_phase++;
            break;

        case ENTITY_LOAD_WAIT_FOR_READ:
            if (entity_resource_read_complete != 0) {
                prepare_resource_queue_sprites();
                entity_load_phase++;
                break;
            }
            return NULL;

        case ENTITY_LOAD_REPLACE:
            resource_slot = find_or_retain_sprite_resource_slot(entity->creature.species, MONSTER_SLOT_SUMMONED);
            if (resource_slot == NULL) {
                return NULL;
            }
            actor_sprite = NODE_HEADER(entity)->sprite;
            spawn = load_monster_code_module(entity->creature.species, resource_slot, MONSTER_MODULE_WAIT);
            spawned = spawn(MONSTER_SPAWN_HELPER | MONSTER_SPAWN_READY, actor_sprite->tile_x, actor_sprite->tile_y,
                            entity->creature.ground_height - 0x20);
            if (spawned == NULL) {
                return NULL;
            }
            action_source = entity;
            state_dst = spawned;
            saved_next_header = state_dst->creature.next_actor_header;
            saved_previous_header = state_dst->creature.previous_actor_header;
            memcpy(state_dst, entity, ACTOR_STATE_COPY_SIZE);
            spawned->creature.weapon = NULL;
            spawned->creature.shield = NULL;
            spawned->creature.next_actor_header = saved_next_header;
            spawned->creature.previous_actor_header = saved_previous_header;
            init_monster_from_stats(spawned, spawned->creature.species);

            template_recipient = spawned;
            actor_sprite = NODE_HEADER(spawned)->sprite;
            actor_sprite->scale_x = actor_sprite->scale_y = ONE;
            copy_actor_element_flags(spawned, entity);
            apply_actor_template_and_class(template_recipient, spawned->creature.species, NULL);
            copy_entity_record(spawned, &entity->creature);
            spawned->creature.property_flags &= ~ACTOR_PARTY_MEMBER;

            state_dst->action_callback.handler = action_source->action_callback.handler;
            state_dst->height_offset.value = action_source->height_offset.value;
            state_dst->sprite_direction = action_source->sprite_direction;
            state_dst->action_state_flags = action_source->action_state_flags;
            state_dst->action_id = action_source->action_id;
            state_dst->action_phase = action_source->action_phase;

            familiar_slot = find_player_familiar_slot(entity);
            player = primary_actor_record;
            player->tail.player.familiars[familiar_slot] = spawned;
            update_map_cell_flags_with_item_limit(actor_sprite->tile_x, actor_sprite->tile_y,
                                                  TILE_PLAYER_SIDE_COUNT_MASK);
            unlink_entity_node(spawned);
            spawned_node = NODE_HEADER(spawned);
            unlink_node(spawned_node);
            *(u32 *)&spawned_node->update_callback |= NODE_CALLBACK_RUNS;
            NODE_HEADER(entity)->flags |= NODE_REMOVE;
            entity_load_phase = ENTITY_LOAD_BEGIN;
            object_flag_block.flags |= OBJECT_REMOVE_PENDING;
            return NULL;
        default:
            return NULL;
        }
    } else {
        switch (entity_load_phase) {
        case ENTITY_LOAD_BEGIN:
            load_kind = MONSTER_SLOT_FAMILIAR;
            resource_slot = find_or_retain_sprite_resource_slot(entity->creature.species - 1,
                                                                load_kind);
            if (resource_slot != NULL) {
                entity->creature.species--;
                set_packed_2bit_flag(entity->creature.species, CATALOG_MARK_AVAILABLE);
                sprite_resource_image_buffer = &resource_queue_image_buffer;
                loaded_entity_sprite_resource = begin_sprite_resource_load(
                    entity->creature.species, &sprite_resource_completion_flag);
                load_monster_code_module(entity->creature.species, resource_slot, MONSTER_MODULE_QUEUE);
                entity_resource_read_complete = 0;
                Control_CD(CD_QUEUE_CALLBACK, set_byte_one, &entity_resource_read_complete);
            }
            entity_load_phase++;
            break;

        case ENTITY_LOAD_WAIT_FOR_READ:
            if (entity_resource_read_complete == 0) {
                return NULL;
            }
            if (loaded_entity_sprite_resource != NULL) {
                register_and_upload_sprite_resource(entity->creature.species, loaded_entity_sprite_resource);
            }

            entity_load_phase++;
            break;

        case ENTITY_LOAD_REPLACE:
            resource_slot = find_or_retain_sprite_resource_slot(entity->creature.species, MONSTER_SLOT_FAMILIAR);
            if (resource_slot == NULL) {
                return NULL;
            }
            actor_sprite = NODE_HEADER(entity)->sprite;
            spawn = load_monster_code_module(entity->creature.species, resource_slot, MONSTER_MODULE_WAIT);
            replacement = spawn(MONSTER_SPAWN_FAMILIAR, actor_sprite->tile_x, actor_sprite->tile_y,
                                entity->creature.ground_height - 0x20);
            if (replacement != NULL) {
                replacement->creature.property_flags |= ACTOR_PARTY_MEMBER;
                familiar_slot = find_player_familiar_slot(entity);
                player = primary_actor_record;
                familiar_item = ((PlayerRecord *)player)->familiar_items[familiar_slot];
                player->tail.player.familiars[familiar_slot] = replacement;
                familiar_item->subtype = entity->creature.species;
                familiar_record_slots[familiar_item->flags & FAMILIAR_RECORD_MASK] = replacement;

                actor_sprite = NODE_HEADER(replacement)->sprite;
                actor_sprite->scale_x = actor_sprite->scale_y = ONE;
                init_monster_from_stats(replacement, replacement->creature.species);
                template_recipient = replacement;
                copy_actor_element_flags(replacement, entity);
                apply_actor_template_and_class(template_recipient, replacement->creature.species, NULL);
                copy_entity_record(replacement, &entity->creature);

                if (replacement->creature.town_monster_slot < TOWN_MONSTER_COUNT) {
                    s32 table_index = replacement->creature.town_monster_slot;
                    u8 species = replacement->creature.species;
                    GAME_STATE->town_monsters[table_index].species = species;
                    GAME_STATE->town_monster_entries[table_index].subtype = species;
                }
                retain_spawn_resource(replacement->creature.species, MONSTER_SLOT_FAMILIAR);
                replay_actor_status_slots(replacement);
                replacement->creature.facing = entity->creature.facing;
                view_direction = VIEW_DIRECTION(replacement->creature.facing);
                frames = actor_sprite->frameTable;
                set_sprite_group_frame(actor_sprite, frames[view_direction],
                                       actor_sprite->frame_index);
                sprite_resource_image_buffer = &dungeon_resource_buffer.sheet;
                actor_sprite->flags &= ~SPRITE_FLIP_X;
                monster_replacement_complete = pending_actions;
                status->activity_counts.parts.pending_action_count--;
                NODE_SET_REMOVE(entity);
                global_flags = object_flag_block.flags;
                entity->height_offset.value = 0;
                object_flag_block.flags = global_flags | OBJECT_REMOVE_PENDING;
            }
            break;
        default:
            return NULL;
        }
    }
    return NULL;
}
