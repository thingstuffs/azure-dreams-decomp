#include "shared/entity.h"
#include "common.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_index_slots.h"
#include "shared/slus_callbacks.h"
#include "shared/dungeon_trail_views.h"
#include "shared/dungeon_effect_views.h"
#include "engine/node.h"
#include "town/event/state.h"
#include "town/menu.h"
#include "town/menu/object.h"
#include "town/menu/effect.h"

/* fukidasi_set: create a speech bubble object and initialize its part and body from indexed data. */
void fukidasi_set(s32 person_id, s32 part_index, s32 callback_index, s32 duration) {
    ObjectNodeHeader *parent;
    ObjectPosition *parent_position;
    void (*update_callback)(TownObjectRecord *, ObjectPosition *);
    ObjectNodeHeader *entry;
    ObjectNodeHeader *object;
    TownObjectRecord *body;
    ObjectPosition *position;
    void (**callbacks)(TownObjectRecord *);
    SpriteFrameState *sprite;

    parent = NULL;
    parent_position = NULL;
    if (person_id != 0) {
        entry = object_index_slots[person_id].node;
        if (entry != NULL) {
            parent = entry;
            parent_position = entry->position;
        }
    }
    update_callback = decrement_callback_object_timer;

    object = create_town_effect_object(parent, parent_position, update_callback, NULL);
    if (object != NULL) {
        body = NODE_BODY(object);
        position = object->position;
        sprite = object->sprite;
        sprite->source = fukidasi_sprite_sources[part_index];
        register_node_if_unregistered(body, project_sprite_chain);
        position->z.w.i -= 98;
        body->work_90 = 0xA;
        body->timer = duration;
        body->item_slot = part_index;
        body->variant = callback_index;
        callbacks = fukidasi_callbacks;
        body->state_callback = callbacks[callback_index];
    }
}
