#include "dungeon/player.h"
#include "shared/object_flags.h"
#include "shared/actor_property_flags.h"
#include "shared/dungeon_floor.h"
/* Select dungeon spawn tiles and advance staged entity loading.
 * Evidence: proven (string literals).
 * dungeon/engine#g0246 J1[80089000]
 * B1@0x80089000; B1@0x80089080; partial span, complete TU edges unknown.
 */
#include "dungeon/actor/entity_spawn_load.h"
#include "dungeon/item.h"
#include "dungeon/actor.h"
#include "engine/scene.h"
#include "slus.h"
#include "dungeon/level.h"
#include "engine/texture.h"
#include "engine/util.h"

/* Tries random free room tiles, then scans the floor, falling back to valid input coordinates or (1, 1). */
s32 select_dungeon_spawn_tile(u8 *x_out, u8 *y_out)
{
    u16 tile;
    s16 areaIndex;
    s16 x;
    s16 y;
    s32 attempts;
    s32 result;
    DungeonRoom *area;
    DungeonFloorGenerationState *limits;
    DungeonRoom *areas;

    attempts = 0x100;
    limits = &floor_generation_state;
    areas = dungeon_rooms;
    do {
        areaIndex = (u16)generate_random_value() % limits->room_count;
        /* BYTES: Keep the stride product separate from the room table address. */
        area = (DungeonRoom *)((areaIndex * (s32)sizeof(*area)) + (unsigned long)areas);
        if (area->active != 0) {
            x = (u32)(generate_random_value() & 0xFFFF) % area->w;
            y = (u32)(generate_random_value() & 0xFFFF) % area->h;
            x += area->x;
            y += area->y;
            if ((s16)get_offset_map_cell_value_and_flags((s16)(x - 1), y, 0, &tile) != 0) {
                if ((tile & 0xF720) == 0) {
                    result = areaIndex;
                    *x_out = x;
                    *y_out = y;
                    return result;
                }
            }
        }
        attempts--;
    } while (attempts > 0);

    for (y = 1; y < 0x3F; y++) {
        for (x = 1; x < 0x3F; x++) {
            if ((s16)get_offset_map_cell_value_and_flags((s16)(x - 1), y, 0, &tile) != 0) {
                if ((tile & 0xF720) == 0) {
                    result = 0;
                    *x_out = x;
                    *y_out = y;
                    return result;
                }
            }
        }
    }

    if ((u32)(*x_out - 1) < 0x3E) {
        if ((u32)(*y_out - 1) < 0x3E) {
            result = 0;
            return result;
        }
    }
    *x_out = 1;
    *y_out = 1;
    result = 0;
    return result;
}

/* actor_action_reset_value at 0x800DCF5E is addressed relative to 0x800E0000. */
enum { LOAD_PHASE_OFFSET = -0x30A2, LOAD_PHASE_INDEX = LOAD_PHASE_OFFSET / 2 };

/* Advances staged entity loading and replaces the entity while transferring its state. */
ActorRecord *advance_staged_entity_load(SpriteFrameState *unused, ActorRecord *entity)
{
    DungeonGlobalStatus *status = &g_dungeon_status;
    s32 count = (s16)status->activity_counts.parts.pending_action_count;
    ActorRecord *base;
    s32 offset;
    void *load_result;
    u8 *resource_slot;
    ObjectNodeHeader *saved_next_header;
    ObjectNodeHeader *saved_previous_header;
    s32 angle;
    s32 global_flags;
    u16 data_flags;
    u16 remaining_count;
    s32 update_flags;
    s32 update_flags_2;
    s32 flags_result;
    ActorRecord *copy_call_entity;
    void *copy_call_zero;
    s32 scale;
    void *replace_call_zero;
    s32 load_kind;
    ActorRecord *spawned;
    ActorRecord *replacement;
    ObjectNodeHeader *shifted;
    SpriteFrameState *entity_data;
    s16 *mode_page;
    FamiliarItemSlotView *record;
    DungeonItemEntry *record_data;
    ActorRecord *tail_dst;
    EntityCopyBlock *copy_src;
    EntityCopyBlock *copy_dst;
    EntityCopyBlock *copy_end;
    SpawnFunc spawn;

    if (count != 1) {
        return 0;
    }
    if (has_enough_available_nodes(8) == 0) {
        return 0;
    }

    mode_page = (s16 *)0x800E0000;
    if (entity->flags14 & 0x4000) {
        switch (mode_page[LOAD_PHASE_INDEX]) {
        case 0:

        if (read_sound_mode_blocking_status(4) != 0) {
            return 0;
        }
        resource_slot = find_or_retain_sprite_resource_slot(entity->species, 2);
        if (resource_slot == NULL) {
            return 0;
        }
        load_result = queue_cd_resource(entity->species);
        loaded_entity_sprite_resource = load_result;
        load_monster_code_module(entity->species, resource_slot, 0);
        entity_resource_read_complete = 0;
        Control_CD(0xFF, set_byte_one, &entity_resource_read_complete);
        mode_page[LOAD_PHASE_INDEX] = (s16)((u16)mode_page[LOAD_PHASE_INDEX] + 1);
        break;

case 1:
        if (entity_resource_read_complete != 0) {
            func_80047E30();
            mode_page[LOAD_PHASE_INDEX] = (s16)((u16)mode_page[LOAD_PHASE_INDEX] + 1);
            break;
        }
        return 0;

case 2:
        resource_slot = find_or_retain_sprite_resource_slot(entity->species, 2);
        if (resource_slot == NULL) {
            return 0;
        }
        entity_data = NODE_HEADER(entity)->sprite;
        spawn = load_monster_code_module(entity->species, resource_slot, 1);
        spawned = (ActorRecord *)spawn(6, entity_data->tile_x, entity_data->tile_y,
                        (s16)(entity->ground_height - 0x20));
        if (spawned == NULL) {
            return 0;
        }
        base = entity;
        tail_dst = spawned;
        saved_next_header = tail_dst->next_actor_header;
        saved_previous_header = tail_dst->previous_actor_header;
        copy_dst = (EntityCopyBlock *)tail_dst;
        copy_src = (EntityCopyBlock *)entity;
        copy_end = copy_src + 8;
        do {
            *copy_dst = *copy_src;
            copy_src++;
            copy_dst++;
        } while (copy_src != copy_end);
        *(EntityCopyTail *)copy_dst = *(EntityCopyTail *)copy_src;
        spawned->weapon = 0;
        spawned->shield.address = 0;
        spawned->next_actor_header = saved_next_header;
        spawned->previous_actor_header = saved_previous_header;
        func_80042640(spawned, spawned->species);

        copy_call_entity = spawned;
        copy_call_zero = 0;
        scale = 0x1000;
        entity_data = NODE_HEADER(spawned)->sprite;
        entity_data->scale_y = scale;
        entity_data->scale_x = scale;
        spawned->flags14 &= -8;
        spawned->flags1C &= -8;
        spawned->flags14 |= entity->flags14 & 7;
        spawned->flags1C |= entity->flags1C & 7;
        apply_actor_template_and_class(copy_call_entity, spawned->species,
                      copy_call_zero);
        copy_entity_record(spawned, entity);
        spawned->flags14 &= ~0x4000;

        tail_dst->unk_8C.word = base->unk_8C.word;
        tail_dst->height_offset.value = base->height_offset.value;
        tail_dst->sprite_direction = base->sprite_direction;
        tail_dst->action_state_flags = base->action_state_flags;
        tail_dst->action_id = base->action_id;
        tail_dst->action_phase = base->action_phase;

        offset = find_linked_object_slot_index(entity);
        record = (FamiliarItemSlotView *)primary_actor_record;
        offset = (offset << 16) >> 14;
        offset += (s32)record;
        record = (FamiliarItemSlotView *)offset;
        record->familiar = spawned;
        update_map_cell_flags_with_item_limit(entity_data->tile_x, entity_data->tile_y, 0x300);
        unlink_entity_node(spawned);
        shifted = NODE_HEADER(spawned);
        unlink_node(shifted);
        update_flags = 0x80000000;
        flags_result = *(s32 *)&shifted->update_callback;
        *(s32 *)&shifted->update_callback = flags_result | update_flags;
        update_flags = NODE_HEADER(entity)->flags;
        NODE_HEADER(entity)->flags = update_flags | 0x8000;
        update_flags_2 = object_flag_block.flags;
        flags_result = 0;
        *(s16 *)(D_800E0000 + LOAD_PHASE_OFFSET) = 0;
        object_flag_block.flags = update_flags_2 | 0x8000;
        return NULL;
        default:
            return 0;
        }
    } else {
        switch (mode_page[LOAD_PHASE_INDEX]) {
        case 0:

        load_kind = 3;
        resource_slot = find_or_retain_sprite_resource_slot(entity->species - 1,
                                      load_kind);
        if (resource_slot != NULL) {
            entity->species--;
            func_8003E188(entity->species, 0);
            sprite_resource_base = D_80023000;
            load_result = begin_sprite_resource_load(entity->species, &sprite_resource_completion_flag);

            loaded_entity_sprite_resource = load_result;
            load_monster_code_module(entity->species, resource_slot, 0);
            entity_resource_read_complete = 0;
            Control_CD(0xFF, set_byte_one, &entity_resource_read_complete);
        }
        mode_page[LOAD_PHASE_INDEX] = (s16)((u16)mode_page[LOAD_PHASE_INDEX] + 1);
        break;

case 1:
        if (entity_resource_read_complete == 0) {
            return 0;
        }
        if (loaded_entity_sprite_resource != 0) {
            register_and_upload_sprite_resource(entity->species, loaded_entity_sprite_resource);
        }

        mode_page[LOAD_PHASE_INDEX] = (s16)((u16)mode_page[LOAD_PHASE_INDEX] + 1);
        break;

case 2:
        resource_slot = find_or_retain_sprite_resource_slot(entity->species, 3);
        if (resource_slot == NULL) {
            return 0;
        }
        entity_data = NODE_HEADER(entity)->sprite;
        spawn = load_monster_code_module(entity->species, resource_slot, 1);
        replacement = (ActorRecord *)spawn(1, entity_data->tile_x, entity_data->tile_y,
                        (s16)(entity->ground_height - 0x20));
        if (replacement != NULL) {
            replacement->flags14 |= ACTOR_PARTY_MEMBER;
            offset = find_linked_object_slot_index(entity);
            record = (FamiliarItemSlotView *)primary_actor_record;
            offset = (offset << 16) >> 14;
            offset += (s32)record;
            record = (FamiliarItemSlotView *)offset;
            record_data = record->item;
            record->familiar = replacement;
            record_data->subtype = entity->species;
            familiar_record_slots[record_data->flags & 0x1F] = replacement;

            entity_data = NODE_HEADER(replacement)->sprite;
            entity_data->scale_y = 0x1000;
            entity_data->scale_x = 0x1000;
            func_80042640(replacement, replacement->species);
            copy_call_entity = replacement;
            replace_call_zero = 0;
            replacement->flags14 &= -8;
            replacement->flags1C &= -8;
            replacement->flags14 |= entity->flags14 & 7;
            replacement->flags1C |= entity->flags1C & 7;
            apply_actor_template_and_class(copy_call_entity, replacement->species,
                          replace_call_zero);
            copy_entity_record(replacement, entity);

            if (replacement->town_monster_slot < 0x40) {
                s32 table_index = replacement->town_monster_slot;
                u8 table_value = replacement->species;
                GAME_STATE->town_monsters[table_index].species = table_value;
                GAME_STATE->town_monster_entries[table_index].subtype = table_value;
            }
            retain_spawn_resource(replacement->species, 3);
            replay_actor_status_slots(replacement);
            angle = ((u16)entity->facing);
            replacement->facing = angle;
            offset = ((g_game_work.view.camera_rotation.parts.viewAngle + (s16)angle + 0x100) >> 9) & 7;
            select_indirect_table_entry(entity_data, ((u8 *)entity_data->frameTable)[offset],
                          entity_data->frame_index);
            data_flags = entity_data->flags;
            sprite_resource_base = dungeon_resource_buffer;
            entity_data->flags = data_flags & 0xFFFE;
            remaining_count = status->activity_counts.parts.pending_action_count;
            staged_spawn_count = count;
            status->activity_counts.parts.pending_action_count = (s16)(remaining_count - 1);
            /* BYTES: The node's flag halfword is updated through the two bytes before the body pointer. The node header member form changes the generated code. */
            (*(u16 *)((u8 *)entity + -2)) |= 0x8000;
            global_flags = object_flag_block.flags;
            entity->height_offset.value = 0;
            object_flag_block.flags = global_flags | 0x8000;
        }
        break;
        default:
            return 0;
        }
    }
    return 0;
}
