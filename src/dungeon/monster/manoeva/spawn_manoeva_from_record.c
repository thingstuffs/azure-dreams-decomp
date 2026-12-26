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
ObjectNodeHeader *spawn_manoeva_from_record(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite, ActorRecord *actor) {
    s32 spawn_mode;
    ActorRecord *source_ref;
    PlayerRecord *table_base;
    MonsterFactory create_entity;
    s16 table_offset;
    ActorRecord *previous_entity;
    ActorRecord *source_entity;
    ActorRecord *entity;
    void *slot;
    MonsterResourceSlot *type_data;
    ObjectNodeHeader *result;

    /* The positive encoding selects a floor item. Only the other branch uses the actor pointer. */
    source_ref = actor->target;
    if ((s32)actor->target > 0) {
        entity = create_actor_node_at_tile((actor->flags1C >> 0xD) & 1,
                               sprite->tile_x, sprite->tile_y,
                               actor->ground_height,
                               get_item_sprite_source(&dungeon_ground_items[(s16)((s32)actor->target - 1)]));
        if (entity != NULL) {
            entity->flags14 = 0;
            entity->flags1C = 0;
            copy_entity_record(entity, actor);
            entity->flags14 |= ACTOR_STAND_IN;
            entity->flags1C =
                (entity->flags1C | (ACTOR_ARRIVE_PENDING | ACTOR_ASLEEP)) & ~ACTOR_UNAVAILABLE;
        }
    } else {
        entity_spawn_variant_code = 1;
        source_entity = source_ref;

        slot = find_or_retain_sprite_resource_slot(source_entity->species, MONSTER_SLOT_FLOOR);
        type_data = slot;
        if (!((type_data != NULL) && (type_data->resource_id != 0))) {
            slot = find_or_retain_sprite_resource_slot(source_entity->species, MONSTER_SLOT_FAMILIAR);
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
        if (actor->flags1C & ACTOR_PLAYER_SIDE) {
            spawn_mode = 7;
        }
        entity = create_entity(spawn_mode, sprite->tile_x, sprite->tile_y, actor->ground_height);
        if (entity != NULL) {
            func_80042640(entity, entity->species);
            entity->flags14 = 0;
            entity->flags1C = 0;
            copy_entity_record(entity, actor);
            entity->hp++;
            entity->species = source_entity->species;
            NODE_HEADER(entity)->sprite->clut =
                NODE_HEADER(source_entity)->sprite->clut & 3;
            entity->flags14 |= ACTOR_STAND_IN;
            entity->flags1C = (entity->flags1C | ACTOR_ARRIVE_PENDING) & ~ACTOR_UNAVAILABLE;
        }
    }
    if (actor->flags14 & ACTOR_PARTY_MEMBER) {
        table_offset = find_linked_object_slot_index(actor);
        table_base = (PlayerRecord *)dungeon_actor_ring_anchor;
        previous_entity = table_base->actor.tail.player.familiars[table_offset];
        table_base->actor.tail.player.familiars[table_offset] = entity;
        table_base->menu_alternate[table_offset] = previous_entity;
    }
    result = NULL;
    if (entity != NULL) {
        result = NODE_HEADER(entity);
    }
    return result;
}
