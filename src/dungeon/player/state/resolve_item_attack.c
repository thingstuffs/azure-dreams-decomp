#include "common.h"
#include "shared/dungeon_item_entries.h"
#include "shared/record_ptrs.h"
#include "shared/dungeon_status.h"
#include "dungeon/player/item.h"
#include "dungeon/player/state.h"
#include "dungeon/effect/screen.h"
typedef struct Ent Ent;

Ent *prepare_directional_attack();

/* Processes a record and updates its linked state on success. */
s32 resolve_item_attack(DungeonItemEntry *request, void *record_data) {
    SpriteFrameState *record_id;
    ActorRecord *linked_record;

    g_dungeon_status.activity_counts.parts.pending_action_count--;
    record_id = NODE_HEADER(record_data)->sprite;
    copy_item_category_damage(record_data, request);
    prepare_directional_attack(record_data, record_id, ((ActorRecord *)record_data)->facing, 0, 0);
    if (resolve_attack_damage_and_effects((ActorRecord *)record_data, record_id, ((ActorRecord *)record_data)->facing, 0) == 0) {
        return 0;
    }
    linked_record = ((ActorRecord *)record_data)->target;
    if (linked_record != 0) {
        linked_record->target = dungeon_actor_ring_anchor;
    }
    clear_item_slot(request);
    return 1;
}
