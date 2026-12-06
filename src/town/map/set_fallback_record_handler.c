#include "common.h"
#include "shared/object_node.h"
#include "town/map.h"
#include "town/map/object_callbacks_api.h"
#include "town/data.h"

extern s32 D_800A5638;
#include "town/player/effect/initialize_effect_and_adjust_value_g01140.h"
#include "town/player/effect.h"


/* Set the record parameters and handler when the global handlers do not match. */
void set_fallback_record_handler(MapSecondaryCallbackState *record) {
    ObjectNodeHeader *base = ((&scene_object_list_anchor));

    if ((*(s32 * *)&base->update_callback != &D_800A5638) ||
        ((*(s32 **) (((u8 *)base) + 0x20) != &D_800A5A98) &&
         (*(void **) (((u8 *)base) + 0x20) != &update_object_view_transition))) {
        record->current_y = 0x20;
        record->current_z = 0x400;
        record->select_title = select_title_object_handler;
    }
}
