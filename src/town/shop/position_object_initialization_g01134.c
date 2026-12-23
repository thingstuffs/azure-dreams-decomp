/* Position object initialization g01134. */
#include "town/shop/position_object_initialization_g01134.h"
#include "sdk/libgpu.h"
#include "town/scene/collision.h"
#include "town/shop.h"
#include "town/scene.h"
#include "town/event/state.h"
#include "town/player/position.h"
#include "engine/menu.h"
#include "shared/item_ids.h"
#include "dungeon/actor_callbacks_api.h"

/* Initialize the record and active flag, then install the object handler. */
void start_item_object_motion(TownObjectRecord *object, TownObjectRecord *state, ObjectPosition *position, struct SpriteFrameState *unused_sprite) {
    state->collider.head.active = 1;
    position->velocity_x.v = 0;
    position->velocity_y.v = 0;
    position->velocity_z.v = -0xE0000;
    add_motion_deltas_to_position(position);
    object->state_callback = update_falling_motion;
}

/* Creates an object at the supplied position and initializes its graphics and state. */
ObjectNodeHeader *create_item_object_at(DungeonItemEntry *config, ObjectPosition *position) {
    u8 type;
    TownObjectRecord *state;
    SpriteFrameState *render;
    ObjectPosition *coords;
    ObjectNodeHeader *object;

    object = allocate_list_node(0x136, &scene_object_list_anchor.next);
    if (object == 0) {
        return 0;
    }
    coords = object->position;
    render = object->sprite;
    coords->x.w.i = position->x.w.i;
    coords->y.w.i = position->y.w.i;
    state = NODE_BODY(object);
    coords->z.w.i = position->z.w.i;
    render->scale_x = render->scale_y = ONE;
    render->color.word = COLOR_NEUTRAL;
    state->creation_argument = 0;
    state->spawn_entry = 0;
    state->shared_animation = 0;
    state->item.subtype = config->subtype;
    state->item.kind = config->kind;
    state->item.amount = config->amount;
    state->item.flags = config->flags;
    init_scene_node_mode_4(&state->collider.head, coords, &item_object_bounds);
    initialize_optional_object_state(state, coords, render, item_object_state_handlers);
    type = state->item.kind;
    if (type == ITEM_KIND_EGG) {
        state->collider.head.bounds = &tall_item_object_bounds;
    }
    if (type == ITEM_KIND_EGG && type == state->item.kind) {
        render->source = item_effect_descriptor;
    } else {
        render->source = lookup_item_category_mapped_value(state->item.kind, state->item.subtype);
    }
    object->update_callback = &dispatch_object_or_switch_alternate_state;
    start_item_object_motion(state, state, coords, render);

    return object;
}

/* Clears all 20 shop_record_queue words in reverse order. */
void clear_shop_record_queue(void) {
    s32 index;

    for (index = 19; index >= 0; index--) {
        shop_record_queue[index].word = 0;
    }
}

/* Inserts a record into the first free slot, discarding the first record if full. */
void enqueue_shop_record(DungeonItemEntry *item) {
    QueuedTownItem *dst;
    s32 slot;

    slot = 0;
    dst = shop_record_queue;
    while (slot < 20) {
        if (dst->item.kind == 0) {
            break;
        }
        slot++;
        dst++;
    }

    if (slot == 20) {
        for (slot = 0; slot < 19; slot++) {
            shop_record_queue[slot] = shop_record_queue[slot + 1];
        }
    }

    shop_record_queue[slot].item.subtype = item->subtype;
    shop_record_queue[slot].item.kind = item->kind;
    shop_record_queue[slot].item.amount = item->amount;
    shop_record_queue[slot].item.flags = item->flags;
}

/* Returns the address of shop_record_queue. */
DungeonItemEntry *get_shop_record_queue(void) {
    return &shop_record_queue[0].item;
}

/*
 * Shifts shop_record_queue words left while the current word second byte is nonzero, stopping
 * after at most 19 moves and clearing the vacated word.
 */
void dequeue_shop_record(void) {
    s32 entry_index;
    QueuedTownItem *entries = shop_record_queue;
    QueuedTownItem *write_entry;
    QueuedTownItem *src;

    entry_index = 0;
    write_entry = entries;
    src = entries + 1;
    while (entry_index < 19) {
        if (write_entry->item.kind == 0) {
            break;
        }
        *write_entry = *src;
        src++;
        entry_index++;
        write_entry++;
    }
    entries[entry_index].word = 0;
}

/* Run the follow-up action when the current record has an eligible type and passes the check. */
void spawn_queued_item_object(ObjectPosition *position) {
    u8 record_type;
    DungeonItemEntry *record;

    record = get_shop_record_queue();
    record_type = record->kind;
    if ((record_type != 0) && (record_type != ITEM_KIND_FAMILIAR) && (create_item_object_at(record, position) != 0)) {
        dequeue_shop_record();
    }
}

/* Process active type-4 town links that have no associated object. */
void enqueue_unlinked_item_entries(void)
{
    SceneCollider *link = town_actor_control.collider.head.next;
    TownObjectRecord *object;

    if (is_map_state_in_special_range() != 0) {
        return;
    }

    for (; link != &town_actor_control.collider.head; link = link->next) {
        /* A ring member's body continues as its town object. */
        object = (TownObjectRecord *)link;
        if (link->mode == 4 && object->state_index != -1 && object->spawn_entry == 0) {
            enqueue_shop_record(&object->item);
        }
    }
}
