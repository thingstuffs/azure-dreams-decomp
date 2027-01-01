/* Queue loose items when leaving a map and throw them back into play one at a time. */
#include "town/map/loose_item_respawn.h"
#include "sdk/libgpu.h"
#include "town/scene/collision.h"
#include "town/shop.h"
#include "town/scene.h"
#include "town/event/state.h"
#include "town/player/position.h"
#include "engine/menu.h"
#include "shared/item_ids.h"
#include "dungeon/actor_callbacks_api.h"

/* Launch the item: turn the collider on, throw the item upward and set update_falling_motion to run. */
void start_item_object_motion(TownObjectRecord *object, TownObjectRecord *collider_owner, ObjectPosition *position,
                              struct SpriteFrameState *unused_sprite) {
    collider_owner->collider.head.active = 1;
    position->velocity_x.v = 0;
    position->velocity_y.v = 0;
    position->velocity_z.v = WORLD_UNITS(-14);
    add_motion_deltas_to_position(position);
    object->state_callback = update_falling_motion;
}

/* Creates a town object for a copy of the item at the position and starts its motion; eggs get taller bounds. Returns
 * it, or 0. */
ObjectNodeHeader *create_item_object_at(DungeonItemEntry *config, ObjectPosition *position) {
    u8 type;
    TownObjectRecord *item_object;
    SpriteFrameState *render;
    ObjectPosition *coords;
    ObjectNodeHeader *object;

    object = alloc_list_node(NODE_WITH_ANIMATION | NODE_TOWN_OBJECT, &scene_object_list_anchor.next);
    if (object == NULL) {
        return NULL;
    }
    coords = object->position;
    render = object->sprite;
    coords->x.w.i = position->x.w.i;
    coords->y.w.i = position->y.w.i;
    item_object = NODE_BODY(object);
    coords->z.w.i = position->z.w.i;
    render->scale_x = render->scale_y = ONE;
    render->color.word = COLOR_NEUTRAL;
    item_object->creation_argument.spawn_word = 0;
    item_object->spawn_entry = NULL;
    item_object->shared_animation = 0;
    item_object->item.subtype = config->subtype;
    item_object->item.kind = config->kind;
    item_object->item.amount = config->amount;
    item_object->item.flags = config->flags;
    init_scene_item_collider(&item_object->collider.head, coords, &item_object_bounds);
    init_optional_object_state(item_object, coords, render, item_object_state_handlers);
    type = item_object->item.kind;
    if (type == ITEM_KIND_EGG) {
        item_object->collider.head.bounds = &tall_item_object_bounds;
    }
    if (type == ITEM_KIND_EGG && type == item_object->item.kind) {
        render->source = item_effect_descriptor;
    } else {
        render->source = get_item_icon(item_object->item.kind, item_object->item.subtype);
    }
    object->update_callback = &update_item_or_suspend_offscreen_collider;
    start_item_object_motion(item_object, item_object, coords, render);

    return object;
}

/* Clears all 20 town_item_respawn_queue words in reverse order. */
void clear_town_item_respawn_queue(void) {
    s32 index;

    for (index = TOWN_RESPAWN_QUEUE_LAST_INDEX; index >= 0; index--) {
        town_item_respawn_queue[index].word = 0;
    }
}

/* Inserts a record into the first free slot, discarding the first record if full. */
void enqueue_town_item_for_respawn(DungeonItemEntry *item) {
    s32 slot;

    slot = 0;
    while (slot < TOWN_RESPAWN_QUEUE_CAPACITY) {
        if (town_item_respawn_queue[slot].item.kind == ITEM_KIND_NONE) {
            break;
        }
        slot++;
    }

    if (slot == TOWN_RESPAWN_QUEUE_CAPACITY) {
        for (slot = 0; slot < TOWN_RESPAWN_QUEUE_LAST_INDEX; slot++) {
            town_item_respawn_queue[slot] = town_item_respawn_queue[slot + 1];
        }
    }

    town_item_respawn_queue[slot].item.subtype = item->subtype;
    town_item_respawn_queue[slot].item.kind = item->kind;
    town_item_respawn_queue[slot].item.amount = item->amount;
    town_item_respawn_queue[slot].item.flags = item->flags;
}

/* Return a pointer to the first respawn item's storage in town_item_respawn_queue, even when the queue is empty. */
DungeonItemEntry *get_first_town_respawn_item(void) {
    return &town_item_respawn_queue[0].item;
}

/* Drops the front item of town_item_respawn_queue and moves the others up.
 */
void dequeue_town_respawn_item(void) {
    s32 entry_index;

    for (entry_index = 0; entry_index < TOWN_RESPAWN_QUEUE_LAST_INDEX; entry_index++) {
        if (town_item_respawn_queue[entry_index].item.kind == ITEM_KIND_NONE) {
            break;
        }
        town_item_respawn_queue[entry_index] = town_item_respawn_queue[entry_index + 1];
    }
    town_item_respawn_queue[entry_index].word = 0;
}

/* Spawn the first item in the town respawn queue at the given position unless it is empty or a familiar. Dequeue it
 * only on success. */
void spawn_queued_item_object(ObjectPosition *position) {
    u8 record_type;
    DungeonItemEntry *record;

    record = get_first_town_respawn_item();
    record_type = record->kind;
    if ((record_type != ITEM_KIND_NONE) && (record_type != ITEM_KIND_FAMILIAR) &&
        (create_item_object_at(record, position) != NULL)) {
        dequeue_town_respawn_item();
    }
}

/* Outside the monster hut, queues for respawn the item of each mode-4 object that has no spawn entry and whose
 * state_index is not -1. */
void enqueue_unlinked_item_entries(void) {
    SceneCollider *link = town_actor_control.collider.head.next;
    TownObjectRecord *object;

    if (is_in_monster_hut_map() != 0) {
        return;
    }

    for (; link != &town_actor_control.collider.head; link = link->next) {
        /* A ring member's body continues as its town object. */
        object = (TownObjectRecord *)link;
        if (link->mode == COLLIDER_ITEM && object->state_index != TOWN_ITEM_NO_HANDLERS &&
            object->spawn_entry == NULL) {
            enqueue_town_item_for_respawn(&object->item);
        }
    }
}
