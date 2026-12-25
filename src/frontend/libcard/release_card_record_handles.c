#include "frontend/libcard.h"
#include "shared/object_flags.h"
#include "engine/menu.h"

void release_card_record_handles(ObjectNodeHeader *object) {
    CardSaveMenuBody *menu;
    s32 index;
    menu = NODE_BODY(object);
    if (object != 0) {
        set_object_cleanup_flag(menu->backdrop);
        func_80024EEC(menu->surface);
        func_80027458(menu->heading);
        for (index = 0; index < 5; index++) {
            ObjectNodeHeader *handle = menu->slots[index];
            func_80024184(handle);
        }
        object->flags |= NODE_REMOVE;
        object_removal_flags |= OBJECT_REMOVE_PENDING;
    }
}
