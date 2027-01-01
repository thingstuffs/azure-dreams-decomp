/* Find actors by menu index and list the player and familiars in display order. */
/* Find actors by menu index and list the player and familiars in display order. */
#include "dungeon/menu_cache.h"
#include "dungeon/menu/state.h"

static inline PlayerRecord *menu_player(void) {
    return (PlayerRecord *)primary_actor_record;
}

/* Check both current familiars before looking for a familiar temporarily replaced in either slot. Return MENU_ACTOR_NO_FAMILIAR_SLOT if neither matches. */
/* Check both current familiars before looking for a familiar temporarily replaced in either slot. Return MENU_ACTOR_NO_FAMILIAR_SLOT if neither matches. */
s32 get_menu_actor_index(ActorRecord *actor) {
    if (actor == primary_actor_record->tail.player.familiars[COLLAR_SLOT_RED]) {
        return MENU_ACTOR_R2_FAMILIAR;
    }
    if (actor == primary_actor_record->tail.player.familiars[COLLAR_SLOT_BLUE]) {
        return MENU_ACTOR_L2_FAMILIAR;
    }
    if (menu_player()->replaced_familiars[COLLAR_SLOT_RED] &&
        actor == menu_player()->replaced_familiars[COLLAR_SLOT_RED]) {
        return MENU_ACTOR_R2_FAMILIAR;
    }
    if (menu_player()->replaced_familiars[COLLAR_SLOT_BLUE] &&
        actor == menu_player()->replaced_familiars[COLLAR_SLOT_BLUE]) {
        return MENU_ACTOR_L2_FAMILIAR;
    }
    return MENU_ACTOR_NO_FAMILIAR_SLOT;
}

ActorRecord *get_menu_actor(s32 index) {
    ActorRecord *actor;
    if (index == MENU_ACTOR_PLAYER) {
        actor = primary_actor_record;
    } else {
        actor = primary_actor_record->tail.player.familiars[index];
    }
    return actor;
}

s32 get_menu_actor_mask(void) {
    s32 mask = primary_actor_record->tail.player.familiars[COLLAR_SLOT_RED] != NULL;
    if (primary_actor_record->tail.player.familiars[COLLAR_SLOT_BLUE] != NULL) {
        mask |= MENU_ACTOR_MASK_L2;
    }
    return mask;
}

/* Put the player first if requested, then append occupied slots in blue, red order. Return the number written. */
/* Put the player first if requested, then append occupied slots in blue, red order. Return the number written. */
s32 list_menu_actor_records(ActorRecord **records, s32 include_primary) {
    s32 count = 0;
    if (include_primary) {
        records[0] = primary_actor_record;
        count = 1;
    }
    if (primary_actor_record->tail.player.familiars[COLLAR_SLOT_BLUE] != NULL) {
        records[count] = primary_actor_record->tail.player.familiars[COLLAR_SLOT_BLUE];
        count++;
    }
    if (primary_actor_record->tail.player.familiars[COLLAR_SLOT_RED] != NULL) {
        records[count] = primary_actor_record->tail.player.familiars[COLLAR_SLOT_RED];
        count++;
    }
    return count;
}

s32 list_menu_actor_records_with_primary(ActorRecord **records) {
    return list_menu_actor_records(records, 1);
}

s32 list_menu_linked_actor_records(ActorRecord **records) {
    return list_menu_actor_records(records, 0);
}

static const u8 cached_familiar_count_by_mask[4] = { 0, 1, 1, 2 };

/* Count the menu's familiar slots whose state is not 0, unavailable ones included. */
s32 count_unlocked_familiar_slots(void) {
    return cached_familiar_count_by_mask[get_familiar_menu_state_mask()];
}
