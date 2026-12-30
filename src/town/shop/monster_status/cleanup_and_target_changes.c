/* Release handled entries and change the monster status target. */
#include "town/shop/monster_status/cleanup_and_target_changes.h"
#include "engine/item.h"
#include "shared/object_flags.h"
#include "town/shop.h"
#include "town/shop/state.h"

/* Processes 24 entries by type and clears the handle and type of handled entries. */
void release_monster_status_entries(ItemMenuPart **entries) {
    s32 entry_index;
    u8 entry_type;
    ItemMenuPart *entry;
    ItemMenuPartPosition *position;

    for (entry_index = 0; entry_index < TOWN_STATUS_PART_COUNT; entry_index++) {
        entry = entries[entry_index];
        position = entry->position;
        entry_type = position->type;
        if (entry_type == MENU_PART_LABEL_GLYPHS) {
            flag_optional_object_for_removal(entry->handler);
            entries[entry_index]->handler = NULL;
            position = entries[entry_index]->position;
            position->type = MENU_PART_NO_OWNED_TEXT;
        } else if (entry_type == MENU_PART_PARSED_STRING) {
            flag_object_for_removal(entry->handler);
            entries[entry_index]->handler = NULL;
            position = entries[entry_index]->position;
            position->type = MENU_PART_NO_OWNED_TEXT;
        }
    }

}

/* Releases what the monster status display holds and asks for its removal, if there is one. */
void remove_monster_status_object(ObjectNodeHeader *object) {
    ShopFirstCallbackObject *objectState;

    if (object != NULL) {
        objectState = NODE_BODY(object);
        release_null_terminated_entries(objectState->allocations);
        release_monster_status_entries(objectState->parts);
        release_monster_status_request_handles(objectState);
        object->flags |= NODE_REMOVE;
        object_removal_flags |= OBJECT_REMOVE_PENDING;
    }
}

/* Points a monster status display at another actor and slot: releases the old entries, rebuilds it and queues a
 * reload. */
void change_monster_status_display_target(s32 objectAddress, struct ActorRecord *actor, s16 slot_index) {
    ShopFirstCallbackObject *objectState;

    if (objectAddress != 0) {
        objectState = NODE_BODY((unsigned long)objectAddress);
        release_monster_status_entries(objectState->parts);
        objectState->slot_index = slot_index;
        objectState->actor = actor;
        build_monster_status_display(objectState);
        queue_monster_status_reload(objectState);
    }
}
