#include "town/person_callbacks_api.h"
#include "common.h"
#include "shared/town_object.h"
#include "town/person/state_updates.h"
#include "engine/script.h"
#include "town/person.h"
#include "town/scene/collision.h"
#include "shared/object_index_slots.h"

extern TownIndexedHandler volatile common_script_handlers[];

/* Dispatches the record handler or clears its pending state. */
void dispatch_record_handler(TownObjectRecord *record, struct ObjectPosition *dispatch_arg, struct SpriteFrameState *dispatch_data, int check_arg) {
    TownIndexedHandler selected;
    long handler_id;
    ObjectIndexSlot *slot;
    TownIndexedHandler handler;
    TownObjectRecord *dispatch_record;
    ObjectPosition *saved_arg;

    if (service_script_controller() == 0) {
        MovingCollider *state;

        dispatch_object_state(record, dispatch_arg, dispatch_data);
        state = &town_actor_control.collider;
        if (&record->collider.head == state->head.selected) {
            state->head.selected = 0;
            return;
        }
    } else {
        slot = &object_index_slots[record->slot];
        handler_id = (u8)slot->motion_id;
        if ((u32) (handler_id - 2) < 0x14U) {
            selected = common_script_handlers[(s8) handler_id];
            dispatch_record = record;
            handler = selected;
            saved_arg = dispatch_arg;
            goto dispatch;
        }
        if ((s8) handler_id >= 0x16) {
            unsigned long table_address;
            saved_arg = dispatch_arg;
            dispatch_record = record;
            handler_id = (s8)handler_id * sizeof(*dispatch_record->indexed_handlers);
            table_address = (unsigned long)dispatch_record->indexed_handlers;
            handler_id += table_address;
            handler = ((TownIndexedHandler *)handler_id)[-0x16];
dispatch:
            handler(dispatch_record, saved_arg, dispatch_data);
            return;
        }
        if ((s8) handler_id < 0) {
            slot->motion_id = 0;
            dispatch_object_state(record, dispatch_arg, dispatch_data);
        }
    }
}
