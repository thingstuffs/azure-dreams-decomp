#include "common.h"
#include "shared/dungeon_item_entries.h"
#include "shared/record_ptrs.h"
#include "shared/dungeon_status.h"
#include "dungeon/player/item.h"
#include "dungeon/player/state.h"
#include "dungeon/effect/screen.h"
typedef struct Ent Ent;


/* Processes a record and updates its linked state on success. */
s32 resolve_item_attack(DungeonItemEntry *request, struct DroppedObjectMotionBody *thrown) {
    SpriteFrameState *record_id;
    ActorRecord *linked_record;
    ActorRecord *actor;

    g_dungeon_status.activity_counts.parts.pending_action_count--;
    actor = (ActorRecord *)thrown;
    record_id = NODE_HEADER(actor)->sprite;
    copy_item_category_damage(actor, request);
    prepare_directional_attack(actor, record_id, actor->facing, 0, 0);
    if (resolve_attack_damage_and_effects(actor, record_id, actor->facing, 0) == 0) {
        return 0;
    }
    linked_record = actor->target;
    if (linked_record != 0) {
        linked_record->target = dungeon_actor_ring_anchor;
    }
    clear_item_slot(request);
    return 1;
}
