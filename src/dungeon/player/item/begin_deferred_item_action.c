#include "common.h"
#include "dungeon/player/item.h"
#include "shared/entity.h"


/* Set the record's state to 0x21 and clear its associated fields. */
void begin_deferred_item_action(void *record_data, void *unused_position, void *unused_sprite, void *unused_actor) {
    ActorRecord *record = record_data;

    record->action_id = 0x21;
    record->action_phase = 0;
    record->unk_8C.handler = 0;
}
