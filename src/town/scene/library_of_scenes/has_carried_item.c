#include "common.h"
#include "town/scene/hooks.h"
#include "town/scene.h"

/* Whether the player carries an item of this kind and id. */
s32 has_carried_item(s32 item_kind, s32 item_id) { return (find_carried_item_index(item_kind, item_id) != -1); }
