#include "frontend/libcard.h"
#include "shared/object_flags.h"
#include "engine/menu.h"
extern s32 D_800814A0;

void release_card_record_handles(ObjectNodeHeader *object) {
    CardSaveMenuBody *menu;
    s32 index;
    menu = NODE_BODY(object);
    if (object != 0) {
        index = 0;
        set_object_cleanup_flag(menu->backdrop);
        func_80024EEC(menu->surface);
        func_80027458(menu->heading);
        do {
            ObjectNodeHeader *handle = menu->slots[index];
            index++;
            func_80024184(handle);
        } while (index < 5);
        object->flags |= NODE_REMOVE;
        D_800814A0 |= OBJECT_REMOVE_PENDING;
    }
}
