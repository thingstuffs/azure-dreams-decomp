#include "dungeon/item/monster_resource_slots_g00325.h"
#include "shared/dungeon_item_entries.h"
#include "common.h"
#include "dungeon/entity_spawn_variant_data.h"
#include "shared/record_ptrs.h"
#include "shared/object_node.h"
#include "dungeon/effect.h"
#include "engine/cd.h"
#include "dungeon/item/actor_target.h"
#include "dungeon/actor/effect.h"
#include "dungeon/item.h"
#include "dungeon/monster/manoeva.h"
#include "engine/entity.h"
#include "dungeon/menu/select.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_flags.h"


/* Create an entity from spawn data and update its tracked reference. */
ObjectNodeHeader *spawn_manoeva_from_record(ActorRecord *body, ObjectPosition *unused1, SpriteFrameState *position, ActorRecord *spawn_data) {
    s32 spawn_mode;
    ActorRecord *source_ref;
    PlayerRecord *table_base;
    MonsterFactory create_entity;
    s32 table_offset;
    ActorRecord *previous_entity;
    ActorRecord *source_entity;
    ActorRecord *entity;
    void *slot;
    MonsterResourceSlot *type_data;
    ObjectNodeHeader *result;

    /* The positive encoding selects a floor item. Only the other branch uses the actor pointer. */
    source_ref = spawn_data->target;
    if (*(s32 *)&spawn_data->target > 0) {
        entity = create_actor_node_at_tile(((u32)spawn_data->flags1C >> 0xD) & 1,
                               position->tile_x, position->tile_y,
                               spawn_data->ground_height,
                               get_item_sprite_source(&dungeon_ground_items[(s16)(*(u16 *)&spawn_data->target - 1)]));
        if (entity != NULL) {
            entity->flags14 = 0;
            entity->flags1C = 0;
            copy_entity_record(entity, spawn_data);
            entity->flags14 |= 0x20000000;
            entity->flags1C =
                (entity->flags1C | 0x02000200) & 0xFFFEFFFF;
        }
    } else {
        entity_spawn_variant_code = 1;
        source_entity = source_ref;

        slot = find_or_retain_sprite_resource_slot(source_entity->species, 1);
        type_data = slot;
        if (!((type_data != NULL) && (type_data->resource_id != 0))) {
            slot = find_or_retain_sprite_resource_slot(source_entity->species, 3);
            type_data = slot;
            result = NULL;
            if (type_data == NULL) {
                return result;
            }
        }
        set_troll_spawn_variant_code(source_entity);
        create_entity = load_monster_code_module(source_entity->species, type_data, 1);
        drain_cd_command_queue();
        spawn_mode = 4;
        if (spawn_data->flags1C & ACTOR_PLAYER_SIDE) {
            spawn_mode = 7;
        }
        entity = create_entity(spawn_mode, position->tile_x, position->tile_y, spawn_data->ground_height);
        if (entity != NULL) {
            func_80042640(entity, entity->species);
            entity->flags14 = 0;
            entity->flags1C = 0;
            copy_entity_record(entity, spawn_data);
            entity->hp++;
            entity->species = source_entity->species;
            NODE_HEADER(entity)->sprite->clut =
                NODE_HEADER(source_entity)->sprite->clut & 3;
            entity->flags14 |= 0x20000000;
            entity->flags1C = (entity->flags1C | 0x02000000) & 0xFFFEFFFF;
        }
    }
    if (spawn_data->flags14 & ACTOR_PARTY_MEMBER) {
        table_offset = find_linked_object_slot_index(spawn_data);
        table_base = (PlayerRecord *)dungeon_actor_ring_anchor;
        previous_entity = table_base->actor.tail.player.familiars[(s16)table_offset];
        table_base->actor.tail.player.familiars[(s16)table_offset] = entity;
        table_base->menu_alternate[(s16)table_offset] = previous_entity;
    }
    result = NULL;
    if (entity != NULL) {
        result = NODE_HEADER(entity);
    }
    return result;
}
