#include "shared/object_node.h"
#include "common.h"
#include "dungeon/item.h"
#include "dungeon/item/effect.h"
#include "dungeon/item/return_magic_sprite_data.h"

/* Start the fade on the actor selected by the return effect. */
s32 create_and_store_pending_actor_fade(void) {
    struct ObjectNodeHeader *result;

    result = create_return_magic_ascent_effect(NODE_HEADER(return_magic_effect_object));
    return_magic_fade_object = result;
    return result != NULL;
}
