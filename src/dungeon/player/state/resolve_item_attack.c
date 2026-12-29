#include "common.h"
#include "shared/dungeon_item_entries.h"
#include "shared/record_ptrs.h"
#include "shared/dungeon_status.h"
#include "dungeon/player/item.h"
#include "dungeon/player/state.h"
#include "dungeon/effect/screen.h"
typedef struct Ent Ent;


/* Resolves a thrown item's hit. If it connects, sets the player as the target's target, uses up the item and returns
 * 1, else 0. */
s32 resolve_item_attack(DungeonItemEntry *request, struct DroppedObjectMotionBody *thrown) {
    SpriteFrameState *sprite;
    ActorRecord *linked_record;
    ActorRecord *actor;

    g_dungeon_status.activity_counts.parts.pending_action_count--;
    actor = (ActorRecord *)thrown;
    sprite = NODE_HEADER(actor)->sprite;
    set_thrown_item_attack_and_luck(actor, request);
    prepare_directional_attack(actor, sprite, actor->creature.facing, ATTACK_OWN_TILE, 0);
    if (resolve_attack_damage_and_effects(actor, sprite, actor->creature.facing, ATTACK_OWN_TILE) == 0) {
        return 0;
    }
    linked_record = actor->creature.target;
    if (linked_record != 0) {
        linked_record->creature.target = &dungeon_player_actor->actor;
    }
    clear_item_slot(request);
    return 1;
}
