#include "common.h"
#include "shared/object_node.h"
#include "town/map.h"
#include "town/map/object_callbacks_api.h"

extern s32 D_800A5638;
#include "town/player/effect/initialize_effect_and_adjust_value_g01140.h"


/* Set the record parameters and handler when the global handlers do not match. */
void set_fallback_record_handler(void *record) {
    ObjectNodeHeader *base = ((u8 *)(&scene_object_list_anchor));

    if ((*(s32 * *)&base->update_callback != &D_800A5638) ||
        ((*(s32 **) (((u8 *)base) + 0x20) != &D_800A5A98) &&
         (*(void **) (((u8 *)base) + 0x20) != &update_object_view_transition))) {
        *(s16 *) ((u8 *) record + 2) = 0x20;
        *(s16 *) ((u8 *) record + 4) = 0x400;
        *(void **) ((u8 *) record + 0x1C) = select_title_object_handler;
    }
}
