/* Position object initialization g01134.
 * Original-file evidence: inferred (adjacency/recipe/locality), inferred-weak - CL:town/func_800A2ACC, CL:town/func_800A2B1C, CL:town/func_800A2CA4, CL:town/func_800A2D54, PD:town/engine:80100AA0.
 */
#include "town/shop/position_object_initialization_g01134.h"
#include "town/scene/collision.h"
#include "town/shop.h"
#include "town/scene.h"
#include "town/event/state.h"
#include "town/player/position.h"
#include "engine/menu.h"

/* Initialize the record and active flag, then install the object handler. */
void start_item_object_motion(TownObjectRecord *object, TownObjectRecord *state, ObjectPosition *position, struct SpriteFrameState *unused_render) {
    state->scene_active = 1;
    position->velocity_x.v = 0;
    position->velocity_y.v = 0;
    position->velocity_z.v = 0xFFF20000;
    add_motion_deltas_to_position(position);
    object->state_callback.as_pm = &D_8009BC44;
}

/* Creates an object at the supplied position and initializes its graphics and state. */
void *create_item_object_at(S_800A027C_5 *config, ObjectPosition *position) {
    u8 type;
    TownObjectRecord *state;
    SpriteFrameState *render;
    ObjectPosition *coords;
    ProjectileObject *object;

    object = (ProjectileObject *)allocate_list_node(0x136, &scene_object_list_anchor.next);
    if (object == 0) {
        return 0;
    }
    coords = object->position;
    render = object->sprite;
    coords->x.w.i = position->x.w.i;
    coords->y.w.i = position->y.w.i;
    state = NODE_BODY(object);
    coords->z.w.i = position->z.w.i;
    render->scale_y = 0x1000;
    render->scale_x = 0x1000;
    render->color.word = 0x808080;
    state->creation_argument = 0;
    state->spawn_active = 0;
    state->shared_animation = 0;
    state->item_subtype = (u8) config->unk_00;
    state->item_kind = (u8) config->unk_01;
    state->unk_4E = (u8) config->unk_02;
    state->unk_4F = (u8) config->unk_03;
    init_scene_node_mode_4(state, coords, &item_object_bounds);
    initialize_optional_object_state(state, coords, render, &item_object_state_handlers);
    type = state->item_kind;
    if (type == 0x12) {
        (*(void **)((u8 *)state + 0xC)) = &tall_item_object_bounds;
    }
    if (type == 0x12 && type == state->item_kind) {
        render->source = &item_effect_descriptor;
    } else {
        render->source = lookup_item_category_mapped_value(state->item_kind, state->item_subtype);
    }
    object->update_callback = &dispatch_object_or_switch_alternate_state;
    start_item_object_motion(state, state, coords, render);

    return object;
}

/* Clears all 20 shop_record_queue words in reverse order. */
void clear_shop_record_queue(void) {
    s32 *entry;
    s32 index;

    index = 19;
    entry = (s32 *)shop_record_queue;
    entry += 19;
    do {
        *entry = 0;
        index--;
        entry--;
    } while (index >= 0);
}

/* Inserts a record into the first free slot, discarding the first record if full. */
void enqueue_shop_record(TownRecord *record) {
    TownRecord *dst;
    s32 slot;

    slot = 0;
    dst = shop_record_queue;
    while (slot < 20) {
        if (dst->bytes.unk1 == 0) {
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

    shop_record_queue[slot].bytes.unk0 = record->bytes.unk0;
    shop_record_queue[slot].bytes.unk1 = record->bytes.unk1;
    shop_record_queue[slot].bytes.unk2 = record->bytes.unk2;
    shop_record_queue[slot].bytes.unk3 = record->bytes.unk3;
}

/* Returns the address of shop_record_queue. */
s32 *get_shop_record_queue(void) {
    return (s32 *)&shop_record_queue;
}

/*
 * Shifts shop_record_queue words left while the current word second byte is nonzero, stopping
 * after at most 19 moves and clearing the vacated word.
 */
void dequeue_shop_record(void) {
    s32 entry_index;
    s32 *entries = (s32 *)&shop_record_queue[0];
    s32 *write_entry;
    s32 *src;

    entry_index = 0;
    write_entry = entries;
    src = entries + 1;
    while (entry_index < 19) {
        if (((u8 *)write_entry)[1] == 0) {
            break;
        }
        *write_entry = *src;
        src++;
        entry_index++;
        write_entry++;
    }
    entries[entry_index] = 0;
}

/* Run the follow-up action when the current record has an eligible type and passes the check. */
void spawn_queued_item_object(s32 check_value) {
    u8 record_type;
    S_800A0504_0 *record;

    record = (S_800A0504_0 *)get_shop_record_queue();
    record_type = record->unk_01;
    if ((record_type != 0) && (record_type != 0x13) && (create_item_object_at(record, check_value) != 0)) {
        dequeue_shop_record();
    }
}

/* Process active type-4 town links that have no associated object. */
void enqueue_unlinked_item_entries(void)
{
    TownLink *sentinel = (TownLink *)&town_actor_control.collider.head;
    TownLink *link = sentinel->next;

    if (is_map_state_in_special_range() != 0) {
        return;
    }

    if (link == sentinel) {
        return;
    }

    do {
        if (link->type == 4 && link->state != -1 && link->object == 0) {
            enqueue_shop_record((u8 *)link + 0x4C);
        }
        link = link->next;
    } while (link != sentinel);
}
