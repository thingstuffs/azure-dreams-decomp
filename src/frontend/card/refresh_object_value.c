#include "common.h"
#include "frontend/card.h"
#include "frontend/card/server_aliases.h"
#include "frontend/card/server_imports.h"

/* Refresh the linked value and request removal. */
void refresh_object_value(CardDevAllocatedObject *object)
{
    if (object != 0) {
        *object->body.value = func_800484A4(object->body.index + 6, object->body.value);
        {
            u16 object_flags = object->node.flags;
            s32 global_flags = card_ui_dirty_flags;

            object->node.flags = object_flags | 0x8000;
            card_ui_dirty_flags = global_flags | 0x8000;
        }
    }
}
