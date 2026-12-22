#include "dungeon/player.h"
/* Starts the effects for restoring a familiar. */
#include "shared/entity.h"
#include "shared/dungeon_item_entries.h"
#include "shared/object_node.h"
#include "dungeon/item/begin_familiar_restoration_effects_g01015.h"
#include "dungeon/player/state.h"
#include "shared/object_flags.h"
#include "dungeon/item.h"
#include "dungeon/actor.h"
#include "dungeon/effect/screen.h"
#include "dungeon/system.h"
#include "engine/scene.h"
#include "shared/actor_status_flags.h"
#include "dungeon/item/message.h"

/* Processes the two object slots if has_enough_available_nodes(2) succeeds. */
s32 begin_familiar_restoration_effects(void)
{
    s32 slot;
    ActorRecord *object;
    SpriteFrameState *linked_object;

    if (has_enough_available_nodes(2) == 0) {
        return 0;
    }

    for (slot = 0; slot < 2; slot++) {
        object = dungeon_actor_ring_anchor->tail.player.familiars[slot];
        if (object != 0) {
            linked_object = NODE_HEADER(object)->sprite;
            create_familiar_restoration_effect(linked_object->tile_x, linked_object->tile_y,
                          object->ground_height);
        }
    }

    return 1;
}

struct DroppedObjectMotionBody;
/* Dispatches a target action according to its type and address. */
s32 use_item_to_draw_full_recovery_circle(ActorRecord *target, DungeonItemEntry *action_id, s16 action_type,
    struct DroppedObjectMotionBody *action_arg) {
    SpriteFrameState *target_data;

    if (action_type == 0xD) {
        return resolve_item_attack(action_id, action_arg);
    }
    if (target == dungeon_actor_ring_anchor) {
        ((PlayerRecord *)target)->pending_item_action = action_id;
        begin_mode_selected_item_action(target, &view_reference_entity, &reference_tile_object, 0);
        return 0;
    }
    if ((u32)target <= 0x9FFFFFFFU) {
        display_actor_item_status_message(target, action_id);
        if (feed_actor_restore_mp(target, entity_action_selectors[target->species] & 3, action_id) == 0) {
            place_actor_item(target, action_id);
            return 1;
        }
        g_dungeon_status.activity_counts.parts.pending_action_count--;
    } else {
        target_data = NODE_HEADER(target)->sprite;
        if (create_five_point_effect(target_data->tile_x, target_data->tile_y,
            target->ground_height, &full_recovery_circle_sprite_sources, 0x2800, 0x802020, D_800C152C) == 0) {
            return 0;
        }
        display_formatted_context_message(full_recovery_circle_message);
    }
    clear_item_slot(action_id);
    return 1;
}

/* Updates a three-stage visual effect, restoring objects and fading the rendered effect. */
void update_familiar_restoration_effect(FamiliarRestorationBody *body, ObjectPosition *position, SpriteFrameState *sprite) {
    s32 object_index;
    s32 step_index;
    s16 mode = body->mode;
    s16 reset_marker;
    u16 grow_angle;
    u16 fade_angle;
    ActorRecord *object_entry;
    ActorRecord *object;
    u16 effect_scale;

    switch (mode) {
    case 0:
        effect_scale = sprite->scale_x;
        effect_scale += (u16)((0x800 - effect_scale) / body->count);
        sprite->scale_x = effect_scale;
        sprite->scale_y = effect_scale;

        body->count--;
        if ((s16)body->count > 0)
            return;

        object_index = 0;
        reset_marker = 0xff;
        while (object_index < 2) {
            object_entry = dungeon_actor_ring_anchor->tail.player.familiars[object_index];
            if (object_entry != NULL) {
                object = object_entry;
                object->current_attack = object->base_attack;
                object->current_defense = object->base_defense;
                for (step_index = 1; step_index < 0x21; step_index++) {
                    clear_slots_of_type(object, (s8)step_index);
                }
                object->hp_delta = reset_marker;
                object->flags1C &= ~(ACTOR_OUT_OF_ACTION | ACTOR_STATUS_MASK | ACTOR_MP_EMPTY);
                cap_pending_actor_value_delta(object);
                object->mp_fraction = reset_marker;
                object->mp = object->max_mp;
                apply_entity_effects(object);
            }
            object_index += 1;
        }

        body->count = 8;
        body->mode += 1;
        return;

    case 1:
        body->particle_height = ((u16)body->particle_height +
            ((0xc0 - body->particle_height) / body->count));
        for (step_index = 0; step_index < 4; step_index++) {
            grow_angle = body->orbit_angle + 0x100;
            body->orbit_angle = grow_angle;
            create_orbiting_color_particle(position->x.w.i, position->y.w.i, position->z.w.i, (s16)grow_angle,
                          body->particle_height, body->angle_delta, 0x802020,
                          body->orbit_radius_shift);
        }
        body->count--;
        if ((s16)body->count > 0)
            return;
        body->count = 4;
        body->mode += 1;
        return;

    case 2:
        body->particle_height = ((u16)body->particle_height -
            (body->particle_height / body->count));
        sprite->color.c.r = (sprite->color.c.r -
            (sprite->color.c.r / body->count));
        sprite->color.c.g = (sprite->color.c.g -
            (sprite->color.c.g / body->count));
        sprite->color.c.b = (sprite->color.c.b -
            (sprite->color.c.b / body->count));
        for (step_index = 0; step_index < 4; step_index++) {
            fade_angle = body->orbit_angle + 0x100;
            body->orbit_angle = fade_angle;
            create_orbiting_color_particle(position->x.w.i, position->y.w.i, position->z.w.i, (s16)fade_angle,
                          body->particle_height, body->angle_delta, 0x802020,
                          body->orbit_radius_shift);
        }
        body->count--;
        if ((s16)body->count > 0)
            return;
        NODE_MARK_REMOVE(body);

        return;
    }
}

/* Create an object at the tile center and initialize its rendering and state. */
void *create_familiar_restoration_effect(s32 tile_x, s32 tile_y, s32 z) {
    ObjectNodeHeader *object;
    ObjectPosition *position;
    SpriteFrameState *render_state;
    FamiliarRestorationBody *object_state;

    object = allocate_list_node(0x12, &scene_object_list_anchor.next);
    if (object != 0) {
        object->update_callback = D_800C1718;
        register_node(object, clipped_sprite_renderer_address);
        position = object->position;
        position->x.w.i = ((s32) (tile_x << 0x10) >> 0xA) + 0x20;
        position->y.w.i = ((s32) (tile_y << 0x10) >> 0xA) + 0x20;
        position->z.w.i = z;
        render_state = object->sprite;
        render_state->source = &familiar_restore_sprite_data[0];
        render_state->color.word = 0x808080;
        render_state->depth_bias = 8;
        object_state = NODE_BODY(object);
        object_state->count = 8;
        object_state->orbit_radius_shift = 7;
    }
    return object;
}
