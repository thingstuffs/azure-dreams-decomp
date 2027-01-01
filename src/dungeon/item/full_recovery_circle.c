#include "dungeon/player.h"
#include "engine/graphics/sprite_list.h"
/* The recovery circle starts one effect per deployed familiar. Each effect restores both occupied slots. */
#include "shared/entity.h"
#include "shared/dungeon_item_entries.h"
#include "shared/object_node.h"
#include "dungeon/item/full_recovery_circle.h"
#include "dungeon/level/movement_limits.h"
#include "dungeon/player/state.h"
#include "shared/object_flags.h"
#include "dungeon/item.h"
#include "dungeon/actor.h"
#include "dungeon/effect/screen.h"
#include "dungeon/system.h"
#include "engine/scene.h"
#include "shared/actor_status_flags.h"
#include "dungeon/item/message.h"

enum {
    FAMILIAR_RESTORE_SCALE_AND_HEAL = 0,
    FAMILIAR_RESTORE_EXTEND_ORBIT = 1,
    FAMILIAR_RESTORE_FADE = 2
};

/* Processes the two object slots if has_enough_available_nodes(2) succeeds. */
s32 begin_familiar_restoration_effects(void) {
    s32 slot;
    ActorRecord *familiar;
    SpriteFrameState *sprite;

    if (has_enough_available_nodes(2) == 0) {
        return 0;
    }

    for (slot = 0; slot < 2; slot++) {
        familiar = dungeon_player_actor->actor.tail.player.familiars[slot];
        if (familiar != NULL) {
            sprite = NODE_HEADER(familiar)->sprite;
            create_familiar_restoration_effect(sprite->tile_x, sprite->tile_y,
                                               familiar->creature.ground_height);
        }
    }

    return 1;
}

struct DroppedObjectMotionBody;
/* Uses the recovery circle item: starts the circle that restores familiars. A monster eats it instead, and thrown it
 * attacks. */
s32 use_item_to_restore_familiars(ActorRecord *target, DungeonItemEntry *item, s16 action_type,
                                  struct DroppedObjectMotionBody *thrown) {
    SpriteFrameState *target_data;

    if (action_type == ITEM_ACTION_THROW_HIT) {
        return resolve_item_attack(item, thrown);
    }
    if (target == &dungeon_player_actor->actor) {
        dungeon_player_actor->pending_item_action = item;
        begin_mode_selected_item_action(target, &view_reference_entity, &reference_tile_object, NULL);
        return 0;
    }
    if (!ITEM_TARGET_IS_RESUMED(target)) {
        display_actor_item_status_message(target, item);
        if (feed_actor_restore_mp(target, species_feed_gains[target->creature.species] & FEED_GAIN_MASK, item) == 0) {
            place_actor_item(target, item);
            return 1;
        }
        g_dungeon_status.activity_counts.parts.pending_action_count--;
    } else {
        target_data = NODE_HEADER(target)->sprite;
        if (create_five_point_effect(target_data->tile_x, target_data->tile_y, target->creature.ground_height,
                                     full_recovery_circle_sprite_sources, 0x2800, 0x802020,
                                     begin_familiar_restoration_effects) == NULL) {
            return 0;
        }
        display_formatted_context_message(full_recovery_circle_message);
    }
    clear_item_slot(item);
    return 1;
}

/* Grows the sprite, then restores both of the player's familiars (attack, defense, statuses, HP, MP), circles
 * particles around it and fades out. */
void update_familiar_restoration_effect(FamiliarRestorationBody *body, ObjectPosition *position,
                                        SpriteFrameState *sprite) {
    s32 object_index;
    s32 step_index;
    s16 mode = body->phase;
    s16 recovery_amount;
    u16 grow_angle;
    u16 fade_angle;
    ActorRecord *slot_familiar;
    ActorRecord *familiar;
    u16 effect_scale;

    switch (mode) {
    case FAMILIAR_RESTORE_SCALE_AND_HEAL:
        effect_scale = sprite->scale_x;
        effect_scale += (0x800 - effect_scale) / body->ticks_left;
        sprite->scale_x = effect_scale;
        sprite->scale_y = effect_scale;

        body->ticks_left--;
        if (body->ticks_left > 0)
            return;

        object_index = 0;
        recovery_amount = 0xff;
        while (object_index < 2) {
            slot_familiar = dungeon_player_actor->actor.tail.player.familiars[object_index];
            if (slot_familiar != NULL) {
                familiar = slot_familiar;
                familiar->creature.current_attack = familiar->creature.base_attack;
                familiar->creature.current_defense = familiar->creature.base_defense;
                for (step_index = 1; step_index < 0x21; step_index++) {
                    end_actor_status_effects(familiar, step_index);
                }
                familiar->creature.hp_delta = recovery_amount;
                familiar->creature.state_flags &= ~(ACTOR_OUT_OF_ACTION | ACTOR_STATUS_MASK | ACTOR_MP_EMPTY);
                cap_hp_delta_at_max_hp(familiar);
                familiar->creature.mp_fraction = recovery_amount;
                familiar->creature.mp = familiar->creature.max_mp;
                apply_entity_effects(&familiar->creature);
            }
            object_index += 1;
        }

        body->ticks_left = 8;
        body->phase += 1;
        return;

    case FAMILIAR_RESTORE_EXTEND_ORBIT:
        body->particle_height += (0xc0 - body->particle_height) / body->ticks_left;
        for (step_index = 0; step_index < 4; step_index++) {
            grow_angle = body->orbit_angle + 0x100;
            body->orbit_angle = grow_angle;
            create_orbiting_color_particle(position->x.w.i, position->y.w.i, position->z.w.i, grow_angle,
                                           body->particle_height, body->angle_delta, 0x802020,
                                           body->orbit_radius_shift);
        }
        body->ticks_left--;
        if (body->ticks_left > 0)
            return;
        body->ticks_left = 4;
        body->phase += 1;
        return;

    case FAMILIAR_RESTORE_FADE:
        body->particle_height -= body->particle_height / body->ticks_left;
        sprite->color.c.r -= sprite->color.c.r / body->ticks_left;
        sprite->color.c.g -= sprite->color.c.g / body->ticks_left;
        sprite->color.c.b -= sprite->color.c.b / body->ticks_left;
        for (step_index = 0; step_index < 4; step_index++) {
            fade_angle = body->orbit_angle + 0x100;
            body->orbit_angle = fade_angle;
            create_orbiting_color_particle(position->x.w.i, position->y.w.i, position->z.w.i, fade_angle,
                                           body->particle_height, body->angle_delta, 0x802020,
                                           body->orbit_radius_shift);
        }
        body->ticks_left--;
        if (body->ticks_left > 0)
            return;
        NODE_MARK_REMOVE(body);

        return;
    }
}

/* Create an object at the tile center and initialize its rendering and state. */
ObjectNodeHeader *create_familiar_restoration_effect(s32 tile_x, s32 tile_y, s32 z) {
    ObjectNodeHeader *object;
    ObjectPosition *position;
    SpriteFrameState *render_state;
    FamiliarRestorationBody *object_state;

    object = alloc_list_node(NODE_WITH_SPRITE, &scene_object_list_anchor.next);
    if (object != NULL) {
        object->update_callback = update_familiar_restoration_effect;
        register_node(object, draw_linked_sprites_clipped);
        position = object->position;
        position->x.w.i = ((tile_x << 16) >> 10) + TILE_CENTER_OFFSET;
        position->y.w.i = ((tile_y << 16) >> 10) + TILE_CENTER_OFFSET;
        position->z.w.i = z;
        render_state = object->sprite;
        render_state->source = &familiar_restore_sprite_data[0];
        render_state->color.word = COLOR_NEUTRAL;
        render_state->depth_bias = 8;
        object_state = NODE_BODY(object);
        object_state->ticks_left = 8;
        object_state->orbit_radius_shift = 7;
    }
    return object;
}
