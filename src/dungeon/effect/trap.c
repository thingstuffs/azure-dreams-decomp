/* Floor traps and the effects they start on actors, the view and the ground. */
/* Floor traps and the effects they start on actors, the view and the ground. */
#include "engine/graphics/sprite_animation.h"
#include "dungeon/level/monster_spawn.h"
#include "dungeon/effect.h"
#include "dungeon/effect/screen.h"
#include "dungeon/data.h"
#include "shared/dungeon_height_query.h"
#include "dungeon/effect_callbacks_api.h"
#include "shared/gpu_packets.h"
#include "dungeon/actor.h"
#include "shared/actor_property_flags.h"
#include "sdk/libgte.h"
#include "shared/actor_status_ids.h"
#include "shared/actor_status_flags.h"
#include "dungeon/actor/state_ids.h"
#include "shared/item_ids.h"
#include "dungeon/effect/trap.h"
#include "dungeon/effect/screen/menu.h"
#include "dungeon/effect/bomb_trap_quad_source.h"
#include "shared/object_node.h"
#include "common.h"
#include "dungeon/level/experience_data.h"
#include "dungeon/entity_spawn_variant_data.h"
#include "dungeon/monster/monster_resource_slots.h"
#include "shared/slus_callbacks.h"
#include "shared/dungeon_status.h"
#include "dungeon/item.h"
#include "dungeon/player.h"
#include "dungeon/system.h"
#include "engine/audio.h"
#include "engine/scene.h"
#include "dungeon/actor/effect.h"
#include "dungeon/menu.h"
#include "dungeon/system/random_range.h"
#include "dungeon/player/object.h"
#include "engine/graphics.h"
#include "dungeon/level.h"
#include "dungeon/actor/object.h"
#include "dungeon/actor/state.h"
#include "sdk/libc.h"
#include "engine/entity.h"
#include "dungeon/item/message.h"
#include "shared/dungeon_image_buffer.h"
#include "slus.h"
#include "shared/entity.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/object_flags.h"
#include "dungeon/actor/status.h"
#include "dungeon/actor/tile_overlap_recovery.h"
#include "shared/dungeon_item_entries.h"
#include "dungeon/level/generation_cell.h"
#include "dungeon/level/tile.h"
#include "shared/entity_height_offsets.h"
#include "shared/dir_step.h"
#include "shared/dungeon_floor.h"
#include "shared/tile_object.h"
#include "dungeon/level/floor_flags.h"
#include "dungeon/level/movement_limits.h"
#include "shared/monster_ids.h"
#include "engine/node.h"
#include "dungeon/level/terrain_surface_height_api.h"
#include "dungeon/system/random.h"

enum {
    REVERSAL_VIEW_FLIP = 0,
    REVERSAL_VIEW_WAIT_STATUS = 1,
    REVERSAL_VIEW_RESTORE = 2
};
#define PRISON_SIDE_COUNT 4

/* Creates the Go Up trap effect at the tile center, holds its owner still and counts a pending action. Returns NULL
 * if none is free. */
ObjectNodeHeader *create_go_up_trap_effect(s16 tile_x, u16 tile_y, s16 height, struct ActorRecord *owner) {
    u16 saved_tile_x = tile_x;
    SpriteFrameState *sprite;
    ObjectNodeHeader *effect;
    TrapOwnedTimedEffectBody *body;
    ObjectPosition *position;
    u32 tile_x_low;
    u32 tile_y_low;

    effect = alloc_flagged_object_node(NODE_SPRITE);
    if (effect != NULL) {
        effect->update_callback = update_go_up_trap_sequence;
        register_node(effect, project_sprite_chain);
        position = effect->position;
        tile_x_low = saved_tile_x;
        position->x.w.i = tile_center(tile_x_low);
        tile_y_low = tile_y & 0xFFFFU;
        position->y.w.i = tile_center(tile_y_low);
        position->z.w.i = height;
        sprite = effect->sprite;
        sprite->color.word = COLOR_NEUTRAL;
        sprite->scale_x = sprite->scale_y = ONE;
        select_record_entry_and_value(sprite, owned_tile_center_sprite_sources, 0);
        body = NODE_BODY(effect);
        body->owner = owner;
        owner->creature.property_flags |= ACTOR_MOTION_HELD;
        play_sound_if_enabled(AUDIO_GO_UP_TRAP);
        g_dungeon_status.activity_counts.parts.pending_action_count++;
    }
    return effect;
}

/* Springs the Go Up trap on the player or a monster by a luck roll; other party members are spared. Returns 0 if no
 * effect was free. */
s32 spring_go_up_trap(ActorRecord *entity) {
    SpriteFrameState *sprite;
    ObjectNodeHeader *effect_node;
    s32 roll;
    s32 early_result;
    s32 remainder;
    s32 random_value;

    if (entity->creature.species != MONSTER_PLAYER) {
        if (entity->creature.property_flags & ACTOR_PARTY_MEMBER) {
            early_result = TRAP_RESULT_RESTORE_CONTROL;
            return early_result;
        }
    }
    if (trap_ignores_luck == TRAP_TRIGGER_BY_STEP) {
        random_value = generate_random_value() & 0xFFFF;
        if (entity->creature.luck != 0) {
            remainder = random_value % entity->creature.luck;
            goto use_remainder;
        }
    }
    roll = 0;
    goto check_roll;
use_remainder:
    roll = remainder;
check_roll:

    if (roll < 0x30) {
        sprite = NODE_HEADER(entity)->sprite;
        effect_node = create_go_up_trap_effect(sprite->tile_x,
                                               sprite->tile_y,
                                               entity->creature.ground_height, entity);
        if (effect_node != NULL) {
            if (entity->creature.species == MONSTER_PLAYER) {
                clear_player_linked_action_flags();
                display_message_after_actor_name(entity, go_up_trap_text);
            }
        }
    } else {
        if (entity->creature.species == MONSTER_PLAYER) {
            display_trap_did_not_work_message();
        }
        return TRAP_RESULT_RESTORE_CONTROL;
    }
    return effect_node != NULL;
}

/* The reversal trap stores its view phase and remaining frames in transition. */
enum ReversalSlot {
    REVERSAL_PHASE_SLOT = 1, /* Select the turn, inverted hold or return step */
    REVERSAL_TICKS_SLOT = 2, /* Divide the remaining rotation by the frames left in this turn */
};

/* Turns the view upside down for the reversal trap and turns it back once the player has acted and reversal has worn
 * off. */
void update_reversal_trap_view(s16 *transition) {
    GameView *view = &g_game_work.view;
    s16 phase = transition[REVERSAL_PHASE_SLOT];
    u16 frames_left;

    switch (phase) {
    case REVERSAL_VIEW_FLIP:
        view->view_rotation_offset.vz +=
            (ANGLE_HALF_TURN - view->view_rotation_offset.vz) / transition[REVERSAL_TICKS_SLOT];
        frames_left = transition[REVERSAL_TICKS_SLOT] - 1;
        transition[REVERSAL_TICKS_SLOT] = frames_left;
        if ((s16)frames_left > 0) {
            return;
        }
        transition[REVERSAL_PHASE_SLOT]++;
        view->view_rotation_offset.vz = -ANGLE_HALF_TURN;
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        display_formatted_context_message(z_transition_flip_text);
        return;

    case REVERSAL_VIEW_WAIT_STATUS:
        if ((g_dungeon_status.flags & TURN_PLAYER_ACTED) &&
            (get_entity_effect_value(&dungeon_player_actor->actor.creature, STATUS_REVERSAL) == 0)) {
            transition[REVERSAL_TICKS_SLOT] = 16;
            transition[REVERSAL_PHASE_SLOT]++;
            g_dungeon_status.activity_counts.parts.pending_action_count++;
            start_camera_shake(16, 8);
            play_sound_if_enabled(AUDIO_VIEW_SHAKE);
        }
        return;

    case REVERSAL_VIEW_RESTORE:
        view->view_rotation_offset.vz += (0 - view->view_rotation_offset.vz) / transition[REVERSAL_TICKS_SLOT];
        frames_left = transition[REVERSAL_TICKS_SLOT] - 1;
        transition[REVERSAL_TICKS_SLOT] = frames_left;
        if ((s16)frames_left <= 0) {
            DungeonGlobalStatus *dungeon_status = &g_dungeon_status;
            u8 *message = z_transition_end_text;
            dungeon_status->activity_counts.parts.pending_action_count--;
            view->view_rotation_offset.vz = 0;
            display_formatted_context_message(message);
            NODE_HEADER(transition)->flags |= NODE_REMOVE;
            object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        }

        break;
    }
}

/* Springs the Reversal trap: only the player gets the status, with a view shake, or a message that it is already
 * active. */
s32 spring_reversal_trap(ActorRecord *entity) {
    ObjectNodeHeader *effect;
    s16 status;
    s32 transition_ticks;

    if (entity == &dungeon_player_actor->actor) {
        if (has_enough_available_nodes(1) == 0) {
            return TRAP_RESULT_PENDING;
        }
        status = get_entity_effect_value(&entity->creature, STATUS_REVERSAL);
        if (status == 0) {
            if (set_or_clear_actor_status_slot(entity, STATUS_REVERSAL, 16) >= 0) {
                s16 *transition;

                effect = alloc_flagged_object_node(NODE_SPRITE);
                transition_ticks = 16;
                effect->update_callback = update_reversal_trap_view;
                transition = NODE_BODY(effect);
                transition[REVERSAL_TICKS_SLOT] = transition_ticks;
                g_dungeon_status.activity_counts.parts.pending_action_count++;
                start_camera_shake(transition_ticks, 8);
                play_sound_if_enabled(AUDIO_VIEW_SHAKE);
                return TRAP_RESULT_RESTORE_CONTROL;
            }
        } else {
            display_formatted_context_message(&z_transition_already_active_text);
        }
    }
    return TRAP_RESULT_RESTORE_CONTROL;
}

/* Springs the slow trap: by a luck roll lowers the actor's speed, with a burst and sound if it is on screen. Returns
 * 1. */
s32 spring_slow_trap(ActorRecord *entity) {
    u8 notify_failure = 0;
    s32 random_value;
    s16 roll_or_failure;
    SpriteFrameState *sprite;
    u8 *luck = &entity->creature.luck;

    if (!trap_ignores_luck &&
        (random_value = generate_random_value() & 0xffff,
         *luck)) {
        s32 remainder;

        remainder = random_value % luck[0];
        roll_or_failure = remainder;
    } else {
        roll_or_failure = 0;
    }
    if (roll_or_failure < 0x30 && set_or_clear_actor_status_slot(entity, STATUS_SPEED, -16) >= 0) {
        sprite = NODE_HEADER(entity)->sprite;
        if (!(sprite->flags & SPRITE_OFFSCREEN)) {
            spawn_randomized_particle_burst(tile_origin(sprite->tile_x) | TILE_SIZE / 2,
                                            tile_origin(sprite->tile_y) | TILE_SIZE / 2,
                                            entity->creature.ground_height, 0x202020, BLEND_SUBTRACT, BURST_SOUND_OFF);
            play_sound_if_enabled(AUDIO_HARM);
        }
        if (entity->creature.property_flags & ACTOR_PARTY_MEMBER) {
            display_message_after_actor_name(entity, slow_trap_text);
        }
    } else {
        roll_or_failure = entity->creature.species == MONSTER_PLAYER;
        notify_failure = roll_or_failure;
    }
    roll_or_failure = notify_failure;
    if (roll_or_failure) {
        display_trap_did_not_work_message();
    }
    return TRAP_RESULT_RESTORE_CONTROL;
}

/* Warps the actor at random unless its luck saves it. Returns -1 after a warp, 0 after a forced one and 1 if it
 * failed. */
s32 spring_warp_trap(ActorRecord *entity) {
    s16 roll;
    s16 luck;
    s32 random_value;
    s32 remainder;
    s16 outcome;
    s32 feedback_kind;
    s32 feedback_or_result;

    outcome = 0;
    if (trap_ignores_luck == TRAP_TRIGGER_BY_STEP) {
        random_value = generate_random_value() & 0xFFFF;
        if (entity->creature.luck != 0) {
            luck = entity->creature.luck;
            remainder = random_value % luck;
            roll = remainder;
        } else {
            roll = 0;
        }
    } else {
        roll = 0;
    }
    if (roll < 0x40) {
        begin_actor_random_warp(entity, NODE_HEADER(entity)->position,
                                NODE_HEADER(entity)->sprite, entity);
        play_sound_if_enabled(AUDIO_TELEPORT);
        if (trap_ignores_luck != TRAP_TRIGGER_BY_STEP) {
            outcome = -1;
        }
        feedback_kind = entity->creature.species == MONSTER_PLAYER;
    } else {
        outcome = 1;
        feedback_kind = (entity->creature.species == MONSTER_PLAYER) * 2;
    }
    feedback_or_result = feedback_kind;
    if (feedback_or_result != 0) {
        if (feedback_or_result == 1) {
            display_message_after_actor_name(entity, warp_trap_text);
        } else {
            display_trap_did_not_work_message();
        }
    }
    if (outcome < 0) {
        return TRAP_RESULT_PENDING;
    }
    if (outcome != 0) {
        feedback_or_result = TRAP_RESULT_RESTORE_CONTROL;
    } else {
        feedback_or_result = TRAP_RESULT_KEEP_ACTION;
    }
    return feedback_or_result;
}

/* Springs the chaos trap: tries to confuse the actor for 16 status updates, with a better chance while
 * trap_ignores_luck is set, and shows a burst with a sound on a visible success. */
s32 spring_chaos_trap(ActorRecord *actor) {
    s32 chance = STATUS_ROLL_NORMAL;
    SpriteFrameState *sprite;

    if (trap_ignores_luck != TRAP_TRIGGER_BY_STEP) {
        chance = STATUS_ROLL_FORCED;
    }
    if (try_apply_confusion_status(actor, chance, 16) == 0) {
        if (actor->creature.species == MONSTER_PLAYER) {
            display_trap_did_not_work_message();
            return TRAP_RESULT_RESTORE_CONTROL;
        }
        return TRAP_RESULT_RESTORE_CONTROL;
    }
    sprite = NODE_HEADER(actor)->sprite;
    if (!(sprite->flags & SPRITE_OFFSCREEN)) {
        spawn_randomized_particle_burst(tile_origin(sprite->tile_x) | TILE_SIZE / 2,
                                        tile_origin(sprite->tile_y) | TILE_SIZE / 2,
                                        actor->creature.ground_height, 0x802020, BLEND_ADD, BURST_SOUND_OFF);
        play_sound_if_enabled(AUDIO_CONFUSED);
    }
    return TRAP_RESULT_RESTORE_CONTROL;
}

/* Moves a bomb blast one tile: hits the actor there, sets off another bomb, else destroys the floor object, and
 * destroys items. */
void update_bomb_trap_ray_damage(FivePartTargetEffectBody *effect) {
    ActorRecord *target;
    s16 entry_index;

    effect->x += dir_step_x[effect->direction];
    effect->y += dir_step_y[effect->direction];
    target = find_object_near_tile_height(effect->x, effect->y, effect->z);
    if (target) {
        apply_attack_power_and_element_effects(target, 6, dungeon_player_actor->actor.creature.level,
                                               ACTOR_ELEMENT_FIRE | HIT_NOT_REFLECTED,
                                               effect->direction << DIRECTION_SHIFT, NULL, 3);
    }
    entry_index = find_entry_at_tile_coordinates(effect->x, effect->y, effect->z);
    if (entry_index >= 0) {
        if (floor_objects[entry_index].subtype == TRAP_ID_BOMB) {
            spring_bomb_trap(NULL, entry_index);
        } else {
            CLEAR_ITEM_ENTRY(&floor_objects[entry_index]);
        }
    }
    entry_index = find_floor_item_at_tile_and_height(effect->x, effect->y, effect->z);
    if (entry_index >= 0) {
        CLEAR_ITEM_ENTRY(&dungeon_ground_items[entry_index]);
    }
    effect->ticks_remaining--;
    if (!effect->ticks_remaining) {
        NODE_MARK_REMOVE(effect);
    }
}

enum BombRayStyle {
    BOMB_RAY_NARROW_ADD = 0,
    BOMB_RAY_WIDE_QUARTER_ADD = 1
};

/* The last create_bomb_trap_ray argument sets DirectionalTrapBody.paired_segment. */
enum BombRayRole {
    BOMB_RAY_EMITTER = 0, /* Emit a narrow ray and a wide ray on every update */
    BOMB_RAY_NO_BRANCH = 1, /* Move and expire without emitting any more rays */
};

/* Updates directional motion, emits paired effects, and marks completion when the timer expires. */
void update_bomb_trap_ray(DirectionalTrapBody *effect, ObjectPosition *position) {
    position->velocity_x.w.i += rcos(effect->direction) >> 6;
    position->velocity_y.w.i += rsin(effect->direction) >> 6;
    if (effect->paired_segment == BOMB_RAY_EMITTER) {
        create_bomb_trap_ray((u16)position->x.w.i >> TILE_SHIFT, (u16)position->y.w.i >> TILE_SHIFT, position->z.w.i,
                             effect->direction, BOMB_RAY_NARROW_ADD, BOMB_RAY_NO_BRANCH);
        create_bomb_trap_ray((u16)position->x.w.i >> TILE_SHIFT, (u16)position->y.w.i >> TILE_SHIFT, position->z.w.i,
                             effect->direction, BOMB_RAY_WIDE_QUARTER_ADD, BOMB_RAY_NO_BRANCH);
    }
    effect->ticks_left--;
    if (effect->ticks_left <= 0) {
        NODE_MARK_REMOVE(effect);
    }
}

/* Create a dungeon object at the tile center and initialize its rendering settings. */
ObjectNodeHeader *create_bomb_trap_ray(s16 tile_x, s16 tile_y, s16 z, s16 angle, s16 render_mode,
                                       u16 paired_segment) {
    ObjectNodeHeader *obj;
    ObjectPosition *position;
    DirectionalTrapBody *effect;
    SpriteFrameState *sprite;
    s16 world_x;
    s16 world_y;
    s16 saved_render_mode;
    obj = alloc_flagged_object_node(NODE_SPRITE | NODE_EVICTABLE);
    saved_render_mode = render_mode;
    if (obj != NULL) {
        obj->update_callback = update_bomb_trap_ray;
        register_node(obj, draw_linked_segment_aligned_quads);
        world_x = tile_center(tile_x);
        position = obj->position;
        position->x.w.i = world_x;
        position->velocity_x.w.i = world_x;
        world_y = tile_center(tile_y);
        position->y.w.i = world_y;
        position->velocity_y.w.i = world_y;
        position->z.w.i = z;
        position->velocity_z.w.i = z;
        sprite = obj->sprite;
        sprite->color.word = COLOR_NEUTRAL;
        sprite->source = tile_effect_quad_source;
        sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        if (render_mode != BOMB_RAY_NARROW_ADD) {
            sprite->scale_y = ONE;
        } else {
            sprite->scale_y = ONE / 4;
        }
        sprite->scale_x = sprite->scale_y;
        if (saved_render_mode == BOMB_RAY_NARROW_ADD) {
            sprite->tpage_abr = BLEND_ADD;
        } else {
            sprite->tpage_abr = BLEND_ADD_QUARTER;
        }
        sprite->depth_bias = 32;
        effect = NODE_BODY(obj);
        effect->direction = angle;
        effect->ticks_left = 8;
        effect->paired_segment = paired_segment;
    }
    return obj;
}

/* All three channels of the bomb flash converge on this level. */
#define BOMB_FLASH_PEAK 0xE0 /* Raise red, green and blue to the peak before fading to black */

/* TrapFadeWork.phase selects the direction of the bomb flash fade. */
enum BombFlashPhase {
    BOMB_FLASH_BRIGHTEN = 0, /* Interpolate the channels toward the peak over four frames */
    BOMB_FLASH_FADE_OUT = 1, /* Fade to black for sixteen frames and remove the flash */
};

/* Fade the color toward 0xE0, then to black, and flag completion. */
void update_bomb_trap_flash(TrapFadeWork *fade, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    s16 steps;
    s32 blue_step;
    u8 blue;
    u8 red;
    u8 green;

    if (fade->phase == BOMB_FLASH_BRIGHTEN) {
        red = sprite->color.c.r;
        sprite->color.c.r = red + ((BOMB_FLASH_PEAK - red) / fade->frames_left);
        green = sprite->color.c.g;
        steps = fade->frames_left;
        blue = sprite->color.c.b;
        sprite->color.c.g = green + ((BOMB_FLASH_PEAK - green) / steps);
        blue_step = (BOMB_FLASH_PEAK - blue) / fade->frames_left;
        sprite->color.c.b = blue + blue_step;
        fade->frames_left--;
        if (fade->frames_left <= 0) {
            fade->frames_left = 16;
            fade->phase++;
            return;
        }
    } else {
        sprite->color.c.r -= sprite->color.c.r / fade->frames_left;
        sprite->color.c.g -= sprite->color.c.g / fade->frames_left;
        sprite->color.c.b -= sprite->color.c.b / fade->frames_left;
        fade->frames_left--;
        if (fade->frames_left <= 0) {
            NODE_MARK_REMOVE(fade);
        }
    }
}

/* Create an object at grid coordinates and initialize its display and tail data. */
ObjectNodeHeader *create_bomb_trap_flash(s16 grid_x, s16 grid_y, s16 z, s16 angle, s16 size_mode) {
    ObjectNodeHeader *obj;
    TrapFadeWork *fade;
    ObjectPosition *coords;
    SpriteFrameState *desc;

    obj = alloc_flagged_object_node(NODE_SPRITE);
    if (obj != NULL) {
        obj->update_callback = update_bomb_trap_flash;
        register_node(obj, draw_linked_sprites_clipped);
        coords = obj->position;
        coords->x.w.i = tile_center(grid_x);
        coords->y.w.i = tile_center(grid_y);
        coords->z.w.i = z;
        desc = obj->sprite;
        desc->source = tile_effect_quad_source;
        desc->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        desc->scale_y = size_mode != 0 ? 0x6000 : 0x3000;
        desc->scale_x = desc->scale_y;
        desc->tpage_abr = size_mode != 0 ? BLEND_ADD_QUARTER : BLEND_ADD;
        desc->depth_bias = 32;
        fade = NODE_BODY(obj);
        fade->angle = angle;
        fade->frames_left = 4;
        fade->size_mode = size_mode;
    }
    return obj;
}

/* Decrements the record countdown and marks completion when it reaches zero. */
void tick_bomb_trap_duration(FivePartTargetEffectBody *effect) {
    effect->ticks_remaining--;
    if (!(effect->ticks_remaining & 0xFF)) {
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        NODE_MARK_REMOVE(effect);
    }
}

/* The bomb explosion visits its cardinal ray indices in reverse order. */
#define BOMB_LAST_RAY 3 /* Start with the last of the four directions around the timer node */

/* Each bomb node occupies one FivePartTargetEffectRecord in the shared trap buffer. */
#define BOMB_TRAP_RECORD_WORDS 0xA /* Clear the node header and the eight-byte timer or ray body */

/* Explodes a bomb: a timer node, four damage rays, the flash and ray visuals, and fire damage to the actor
 * found there. */
void create_bomb_trap_explosion(u16 x, u16 y, s16 z) {
    s32 direction;
    s32 first_angle;
    s32 base_angle;
    s32 angle;
    ActorRecord *target;
    s32 part_index;
    u16 part_x;
    u16 part_y;
    u16 part_z;
    FivePartTargetEffectRecord *effect;
    FivePartTargetEffectRecord *part;

    effect = init_scene_object_in_buffer(
        0, &dungeon_resource_buffer.trap_nodes[bomb_trap_explosion_index * BOMB_TRAP_NODES], BOMB_TRAP_RECORD_WORDS);
    effect->callback = tick_bomb_trap_duration;
    effect->body.x = x;
    effect->body.y = y;
    effect->body.z = z;
    effect->body.ticks_remaining = 8;
    g_dungeon_status.activity_counts.parts.pending_action_count++;
    for (part_index = BOMB_LAST_RAY; part_index >= 0; part_index--) {
        part = init_scene_object_in_buffer(
            0, &dungeon_resource_buffer.trap_nodes[bomb_trap_explosion_index * BOMB_TRAP_NODES + part_index + 1],
            BOMB_TRAP_RECORD_WORDS);
        part->callback = update_bomb_trap_ray_damage;
        part_x = effect->body.x;
        direction = part_index * 2;
        part->body.x = part_x;
        part_y = effect->body.y;
        part->body.y = part_y;
        part_z = effect->body.z;
        part->body.ticks_remaining = 8;
        part->body.direction = direction;
        part->body.z = part_z;
    }
    base_angle = (part_index << 26) >> 16;
    create_bomb_trap_flash(effect->body.x, effect->body.y, effect->body.z, base_angle, 0);
    create_bomb_trap_flash(effect->body.x, effect->body.y, effect->body.z, base_angle, 1);
    for (part_index = BOMB_LAST_RAY; part_index >= 0; part_index--) {
        angle = (part_index << 26) >> 16;
        first_angle = angle;
        create_bomb_trap_ray(effect->body.x, effect->body.y, effect->body.z, first_angle,
                             BOMB_RAY_NARROW_ADD, BOMB_RAY_EMITTER);
        create_bomb_trap_ray(effect->body.x, effect->body.y, effect->body.z, angle,
                             BOMB_RAY_WIDE_QUARTER_ADD, BOMB_RAY_NO_BRANCH);
    }
    target = find_object_near_tile_height(effect->body.x, effect->body.y, effect->body.z);
    if (target != NULL) {
        apply_attack_power_and_element_effects(target, 0xC, dungeon_player_actor->actor.creature.level,
                                               ACTOR_ELEMENT_FIRE | HIT_NOT_REFLECTED, ANGLE_QUARTER_TURN, NULL, 3);
    }
}

/* Explodes the bomb in a floor slot: for an actor after a luck roll, with no actor (chain blast) only if it is still
 * hidden. Returns 1. */
s32 spring_bomb_trap(ActorRecord *actor, s16 slot) {
    GpuRectBuffer ellipse_rect;
    s16 trap_flags;
    s16 result;
    s16 roll;
    s32 random;
    s32 index;
    s32 position_flags;
    s8 explosion_index;
    s32 entry_flags;
    DungeonItemEntry *trap_entries;
    DungeonFloorObjectPosition *object_positions;
    DungeonItemEntry *entry;
    DungeonFloorObjectPosition *object_position;
    DungeonFloorObjectPosition *blast_position;
    u8 *shared_index;
    s32 blast_slot;
    DungeonFloorObjectPosition *position_table;
    s32 *color;

    if (actor == NULL) {
        trap_entries = floor_objects;
        index = slot;
        entry = index + trap_entries;
        entry_flags = entry->flags;
        if (entry_flags & TRAP_HIDDEN) {
            trap_flags = entry_flags & ~TRAP_HIDDEN;
            object_positions = dungeon_floor_object_positions;
            entry->flags = trap_flags;
            object_position = &object_positions[index];
            shared_index = &bomb_trap_explosion_index;
            position_flags = object_position->flags;
            explosion_index = *shared_index;
            position_flags &= (0xFFFF & ~SPRITE_ANIM_PAUSED);
            explosion_index++;
            object_position->flags = position_flags;
            *shared_index = explosion_index;
        } else {
            return TRAP_RESULT_RESTORE_CONTROL;
        }
    } else {
        if (trap_ignores_luck != TRAP_TRIGGER_BY_STEP) {
            roll = 0;
        } else {
            random = generate_random_value() & 0xFFFF;
            if (actor->creature.luck != 0) {
                roll = random % actor->creature.luck;
            } else {
                roll = 0;
            }
        }

        if (roll >= 0x40) {
            display_trap_did_not_work_message();
            result = TRAP_RESULT_RESTORE_CONTROL;
            return result;
        }

        color = &dungeon_ellipse_parameters.center_color.word;
        *color = 0x00202080;
        ellipse_rect.words[0] = RECT_WORD(832, 256);
        ellipse_rect.words[1] = RECT_WORD(32, 32);
        draw_textured_ellipse(&dungeon_ellipse_parameters, &ellipse_rect, ELLIPSE_CLEAR_RECT, ELLIPSE_OPAQUE);
        bomb_trap_explosion_index = 0;
    }

    position_table = dungeon_floor_object_positions;
    blast_slot = slot;
    blast_position = &position_table[blast_slot];
    create_bomb_trap_explosion(blast_position->x, blast_position->y, blast_position->ground_height);
    play_sound_if_enabled(AUDIO_EXPLOSION);
    return TRAP_RESULT_RESTORE_CONTROL;
}

/* BouncingTrapEffectBody.phase separates the drop from the rebound. */
enum SlamTrapPhase {
    SLAM_TRAP_FALL = 0, /* Fall toward the target and deal damage on impact */
    SLAM_TRAP_BOUNCE = 1, /* Rebound, wobble and fade until the timer expires */
};

/* Drops the slam trap's object on the actor, damages it on impact, then bounces, wobbles and fades the object away. */
void update_slam_trap_object(BouncingTrapEffectBody *effect, ObjectPosition *position, SpriteFrameState *sprite) {
    u16 ticks_or_angle;

    if (effect->phase == SLAM_TRAP_FALL) {
        position->velocity_z.v += WORLD_UNITS(2);

        effect->ticks_left--;
        if (effect->ticks_left == 0) {
            play_sound_if_enabled(AUDIO_VERTICAL_MOTION);
        }

        if (effect->impact_z < position->z.w.i) {
            apply_attack_power_and_element_effects(effect->target, 10,
                                                   dungeon_player_actor->actor.creature.level, HIT_NOT_REFLECTED,
                                                   (effect->hit_direction << 25) >> 16, NULL, 2);

            position->velocity_z.v = -position->velocity_z.v;
            position->velocity_x.v =
                rcos(g_game_work.view.camera_rotation.parts.viewAngle) << 8;
            position->velocity_y.v =
                rsin(g_game_work.view.camera_rotation.parts.viewAngle) << 8;

            sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
            effect->ticks_left = 12;
            effect->phase++;
        }
    } else {
        u16 angle;
        s32 wobble_angle;

        position->velocity_z.v += WORLD_UNITS(8);
        angle = sprite->angle_z;
        angle += (ANGLE_QUARTER_TURN - angle) / effect->ticks_left;
        sprite->angle_z = angle;

        ticks_or_angle = effect->ticks_left;
        wobble_angle = sprite->angle_z;
        if (ticks_or_angle & 1) {
            ticks_or_angle = wobble_angle + 0x100;
        } else {
            ticks_or_angle = wobble_angle - 0x100;
        }
        sprite->angle_z = ticks_or_angle;

        sprite->color.c.r -=
            sprite->color.c.r / effect->ticks_left;
        sprite->color.c.g -=
            sprite->color.c.g / effect->ticks_left;
        sprite->color.c.b -=
            sprite->color.c.b / effect->ticks_left;

        effect->ticks_left--;
        if (effect->ticks_left == 0) {
            g_dungeon_status.activity_counts.parts.pending_action_count--;
            NODE_MARK_REMOVE(effect);
        }
    }

    position->x.v += position->velocity_x.v;
    position->y.v += position->velocity_y.v;
    position->z.v += position->velocity_z.v;
}

/* Springs the slam trap by a luck roll, dropping its object onto the actor. Returns 0 only if no object node is
 * free. */
s32 spring_slam_trap(ActorRecord *actor) {
    s32 random;
    s16 roll;
    s32 tile_x;
    ObjectNodeHeader *effect;
    ObjectPosition *position;
    BouncingTrapEffectBody *effect_state;
    SpriteFrameState *sprite;
    SpriteFrameState *actor_sprite;
    u8 *sprite_source;
    s32 color;
    s32 variant;
    u32 height_offset;
    s32 impact_z;
    ObjectNodeHeader *node;

    if (trap_ignores_luck == TRAP_TRIGGER_BY_STEP) {
        random = generate_random_value() & 0xFFFF;
        if (actor->creature.luck != 0) {
            roll = random % actor->creature.luck;
        } else {
            roll = 0;
        }
    } else {
        roll = 0;
    }

    if (roll < 0x30) {
        effect = alloc_flagged_object_node(NODE_SPRITE);
        if (effect != NULL) {
            node = effect;
            effect->update_callback = update_slam_trap_object;
            register_node(node, project_sprite_chain);

            actor_sprite = NODE_HEADER(actor)->sprite;
            tile_x = actor_sprite->tile_x;
            position = effect->position;
            position->x.w.i = tile_center(tile_x);
            position->y.w.i = tile_center(actor_sprite->tile_y);
            position->z.w.i = actor->creature.ground_height - 512;

            sprite = effect->sprite;
            sprite->scale_x = sprite->scale_y = ONE;
            color = COLOR_NEUTRAL;
            sprite->color.word = color;

            variant = rand();
            if (variant & 3) {
                sprite_source = bouncing_effect_common_source;
            } else {
                sprite_source = bouncing_effect_rare_source;
            }
            sprite->source = sprite_source;
            sprite->tpage_abr = BLEND_ADD;

            height_offset = entity_height_offsets[actor->creature.species];
            effect_state = NODE_BODY(effect);
            impact_z = (u16)actor->creature.ground_height - height_offset;
            effect_state->impact_z = impact_z;
            effect_state->target = actor;
            effect_state->ticks_left = 12;

            g_dungeon_status.activity_counts.parts.pending_action_count++;
            play_sound_if_enabled(AUDIO_TRAP_DROP);
        }
    } else {
        if (actor->creature.species == MONSTER_PLAYER) {
            display_trap_did_not_work_message();
        }
        return TRAP_RESULT_RESTORE_CONTROL;
    }
    return effect != NULL;
}

/* Springs the sleep trap: rolls to put the actor to sleep, with a message, and a burst and sound if it is on screen.
 * Returns 1. */
s32 spring_sleep_trap(ActorRecord *actor) {
    s32 chance;
    SpriteFrameState *sprite;

    chance = STATUS_ROLL_NORMAL;
    if (trap_ignores_luck != TRAP_TRIGGER_BY_STEP) {
        chance = STATUS_ROLL_FORCED;
    }
    if (roll_sleep_effect(actor, chance, 16) == 0) {
        if (actor->creature.species == MONSTER_PLAYER) {
            display_trap_did_not_work_message();
            return TRAP_RESULT_RESTORE_CONTROL;
        }
        return TRAP_RESULT_RESTORE_CONTROL;
    }
    display_message_after_actor_name(actor, sleep_trap_text);
    if (actor->creature.species == MONSTER_PLAYER) {
        show_hud_status_label(sleep_status_label);
    }
    sprite = NODE_HEADER(actor)->sprite;
    if (!(sprite->flags & SPRITE_OFFSCREEN)) {
        spawn_randomized_particle_burst(tile_origin(sprite->tile_x) | TILE_SIZE / 2,
                                        tile_origin(sprite->tile_y) | TILE_SIZE / 2,
                                        actor->creature.ground_height, COLOR_NEUTRAL, BLEND_ADD, BURST_SOUND_OFF);
        play_sound_if_enabled(AUDIO_FALL_ASLEEP);
    }
    return TRAP_RESULT_RESTORE_CONTROL;
}

/* Springs the blinder trap: rolls to blind the actor, with a message, and a burst and sound if it is on screen.
 * Returns 1. */
s32 spring_blinder_trap(ActorRecord *actor) {
    s32 chance;
    SpriteFrameState *sprite;

    chance = STATUS_ROLL_NORMAL;
    if (trap_ignores_luck != TRAP_TRIGGER_BY_STEP) {
        chance = STATUS_ROLL_FORCED;
    }
    if (roll_blind_effect(actor, chance, 16) == 0) {
        if (actor->creature.species == MONSTER_PLAYER) {
            display_trap_did_not_work_message();
            return TRAP_RESULT_RESTORE_CONTROL;
        }
        return TRAP_RESULT_RESTORE_CONTROL;
    }
    display_message_after_actor_name(actor, blinder_trap_text);
    if (actor->creature.species == MONSTER_PLAYER) {
        show_hud_status_label(blind_status_label);
    }
    sprite = NODE_HEADER(actor)->sprite;
    if (!(sprite->flags & SPRITE_OFFSCREEN)) {
        spawn_randomized_particle_burst(tile_origin(sprite->tile_x) | TILE_SIZE / 2,
                                        tile_origin(sprite->tile_y) | TILE_SIZE / 2, actor->creature.ground_height,
                                        COLOR_WHITE, BLEND_SUBTRACT, BURST_SOUND_OFF);
        play_sound_if_enabled(AUDIO_STATUS_GIVEN);
    }
    return TRAP_RESULT_RESTORE_CONTROL;
}

/* Springs the poison trap: tries to poison the actor for 8 status updates, more surely while trap_ignores_luck is
 * set. If it works, shows a message and, on screen, a burst. */
s32 spring_poison_trap(ActorRecord *actor) {
    s32 chance;
    SpriteFrameState *sprite;

    chance = STATUS_ROLL_NORMAL;
    if (trap_ignores_luck != TRAP_TRIGGER_BY_STEP) {
        chance = STATUS_ROLL_FORCED;
    }
    if (roll_poison_effect(actor, chance, 8) == 0) {
        if (actor->creature.property_flags & ACTOR_PARTY_MEMBER) {
            display_trap_did_not_work_message();
            return TRAP_RESULT_RESTORE_CONTROL;
        }
        return TRAP_RESULT_RESTORE_CONTROL;
    }
    display_message_after_actor_name(actor, poison_trap_text);
    if (actor->creature.species == MONSTER_PLAYER) {
        show_hud_status_label(poison_status_label[0]);
    }
    sprite = NODE_HEADER(actor)->sprite;
    if (!(sprite->flags & SPRITE_OFFSCREEN)) {
        spawn_randomized_particle_burst(tile_origin(sprite->tile_x) | TILE_SIZE / 2,
                                        tile_origin(sprite->tile_y) | TILE_SIZE / 2,
                                        actor->creature.ground_height, POISON_PARTICLE_RGB, BLEND_ADD, BURST_SOUND_ON);
    }
    return TRAP_RESULT_RESTORE_CONTROL;
}

/* The prison side uses frame_count to alternate its sprite tint with COLOR_NEUTRAL. */
#define PRISON_DIM_RGB 0x404040 /* Use dark gray on even frames while falling and flashing */

/* PrisonTrapSideBody.state controls each side of the prison trap. */
enum PrisonSideState {
    PRISON_SIDE_FALL = 0, /* Drop the side to ground height and shake the camera on impact */
    PRISON_SIDE_FLASH = 1, /* Flash in place, then let the first side attempt paralysis */
    PRISON_SIDE_FADE = 2, /* Reduce all three color channels until the side disappears */
};

/* Drop one side of the prison trap, flash it and fade it out.
 * Side zero tries to paralyze the target when the flash ends. */
void update_prison_trap_side(PrisonTrapSideBody *effect, ObjectPosition *position, SpriteFrameState *sprite) {
    s16 state;
    s32 color;
    u16 landing_z;

    state = effect->state;
    if (state == PRISON_SIDE_FALL) {
        position->velocity_z.v += WORLD_UNITS(2);
        effect->timer--;
        if (effect->timer == 0) {
            play_sound_if_enabled(AUDIO_VERTICAL_MOTION);
        }
        if ((position->z.w.i + 16) >= effect->threshold) {
            start_camera_shake(8, 8);
            landing_z = effect->threshold;
            position->velocity_z.v = 0;
            position->z.w.i = landing_z;
            effect->timer = 8;
            effect->state++;
            play_sound_if_enabled(AUDIO_STATUS_GIVEN);
        }
        color = PRISON_DIM_RGB;
        if (effect->frame_count & 1) {
            color = COLOR_NEUTRAL;
        }
        sprite->color.word = color;
    } else if (state == PRISON_SIDE_FLASH) {
        color = PRISON_DIM_RGB;
        if (effect->frame_count & 1) {
            color = COLOR_NEUTRAL;
        }
        sprite->color.word = color;
        effect->timer--;
        if (effect->timer <= 0) {
            effect->timer = 16;
            sprite->color.word = COLOR_NEUTRAL;
            effect->state++;
            if (effect->side_index == 0) {
                paralyze_by_prison_trap(effect->target, 0x10);
            }
        }
    } else {
        sprite->color.c.r -= sprite->color.c.r / effect->timer;
        sprite->color.c.g -= sprite->color.c.g / effect->timer;
        sprite->color.c.b -= sprite->color.c.b / effect->timer;
        effect->timer--;
        if (effect->timer <= 0) {
            NODE_MARK_REMOVE(effect);
            g_dungeon_status.activity_counts.parts.pending_action_count -= 1;
        }
    }
    position->z.v += position->velocity_z.v;
    effect->frame_count += 1;
}

/* Tries to paralyze the actor with a threshold of 64 (1024 when the trap ignores luck), for the prison trap. */
void paralyze_by_prison_trap(ActorRecord *target, s32 unused_mask) {
    s32 chance;

    chance = STATUS_ROLL_NORMAL;
    if (trap_ignores_luck != TRAP_TRIGGER_BY_STEP) {
        chance = STATUS_ROLL_FORCED;
    }
    try_apply_paralysis_effect(target, chance, 16);
}

typedef void (*FallingTrapCallback)(PrisonTrapSideBody *, ObjectPosition *, SpriteFrameState *);

/* Tile center moved half a tile in the direction of a signed step. */
static inline s32 sub_tile_offset(s32 step) {
    return (step << 5) + TILE_CENTER_OFFSET;
}

/* Springs the prison trap by a luck roll: four walls appear and then try to paralyze; off screen it tries at once.
 * Returns 0 if there is no room for the four walls. */
s32 spring_prison_trap(ActorRecord *actor, s16 slot_index, s32 slot_bits) {
    ObjectNodeHeader *effect;
    SpriteFrameState *actor_sprite;
    ObjectPosition *position;
    SpriteFrameState *side_sprite;
    PrisonTrapSideBody *body;
    s32 i;
    s16 roll;
    s32 random;

    if (trap_ignores_luck != TRAP_TRIGGER_BY_STEP) {
        roll = 0;
    } else {
        random = generate_random_value() & 0xFFFF;
        if (actor->creature.luck != 0) {
            roll = random % actor->creature.luck;
        } else {
            roll = 0;
        }
    }

    if (roll < 0x30) {
        actor_sprite = NODE_HEADER(actor)->sprite;
        if (actor_sprite->flags & SPRITE_OFFSCREEN) {
            paralyze_by_prison_trap(actor, 0x10);
            return TRAP_RESULT_RESTORE_CONTROL;
        }
        if (has_enough_available_nodes(PRISON_SIDE_COUNT) == 0) {
            return TRAP_RESULT_PENDING;
        }

        for (i = 0; i < PRISON_SIDE_COUNT; i++) {
            effect = alloc_flagged_object_node(NODE_SPRITE);
            effect->update_callback = update_prison_trap_side;
            register_node(effect, draw_linked_sprites_clipped);

            position = effect->position;
            position->x.w.i = tile_origin(actor_sprite->tile_x) + sub_tile_offset(dir_step_x[i * 2]);
            position->y.w.i = tile_origin(actor_sprite->tile_y) + sub_tile_offset(dir_step_y[i * 2]);
            position->z.w.i = actor->creature.ground_height - 512;

            side_sprite = effect->sprite;
            side_sprite->scale_x = ONE;
            side_sprite->scale_y = ONE * 2;
            side_sprite->source = four_owner_sprite_source;
            side_sprite->tpage_abr = BLEND_ADD;
            side_sprite->angle_x = ANGLE_QUARTER_TURN;
            side_sprite->color.word = COLOR_NEUTRAL;
            side_sprite->angle_y = (i << ANGLE_QUADRANT_SHIFT) + ANGLE_QUARTER_TURN;
            side_sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;

            body = NODE_BODY(effect);
            body->threshold = actor->creature.ground_height;
            body->target = actor;
            body->timer = 12;
            body->side_index = i;
            body->target = actor;
            g_dungeon_status.activity_counts.parts.pending_action_count++;
            play_sound_if_enabled(AUDIO_TRAP_DROP);
        }

        return TRAP_RESULT_RESTORE_CONTROL;
    }

    if (actor->creature.species == MONSTER_PLAYER) {
        display_trap_did_not_work_message();
    }
    return TRAP_RESULT_RESTORE_CONTROL;
}

/* When the countdown ends, tries to turn the owner into a frog, ends the pending action and removes itself. */
void apply_frog_status_after_delay(TrapOwnedTimedEffectBody *body) {
    s16 countdown;

    countdown = --body->ticks;
    if (countdown <= 0) {
        apply_frog_status_if_eligible(body->owner, 16);
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        NODE_MARK_REMOVE(body);
    }
}

/* Tries to turn the actor into a frog, except a frog or a Manoeva in certain states; a party member's message names
 * its old form. Returns 0. */
s32 apply_frog_status_if_eligible(ActorRecord *entity, s8 duration) {
    u8 new_species;
    u8 old_species;
    u8 species;

    species = entity->creature.species;
    if (species != MONSTER_FROG) {
        if (((species != MONSTER_MANOEVA) ||
             ((entity->action_data.nodes[0] == NULL) && (entity->tail.scratch.manoeva.linked_child_count == 0))) &&
            (get_entity_effect_value(&entity->creature, STATUS_FROG) == 0)) {
            old_species = entity->creature.species;
            if (set_or_clear_actor_status_slot(entity, STATUS_FROG, duration) >= 0) {
                if (entity->creature.property_flags & ACTOR_PARTY_MEMBER) {
                    new_species = entity->creature.species;
                    entity->creature.species = old_species;
                    display_message_after_actor_name(entity, frog_status_text);
                    entity->creature.species = new_species;
                }
            }
        }
    }
    return 0;
}

/* Return 1 for an active frog status, no free status slot or a roll of 64 or more.
 * Off screen, try the change immediately and return -1. On screen, return 0 if fewer than two nodes
 * are available. Otherwise schedule the attempt for 12 ticks later and return -1. */
s32 spring_frog_trap(ActorRecord *actor) {
    s16 slot_or_roll;
    s32 random_value;
    s32 trap_result;
    SpriteFrameState *sprite;
    ObjectNodeHeader *effect;
    TrapOwnedTimedEffectBody *effect_body;

    trap_result = TRAP_RESULT_RESTORE_CONTROL;
    if (get_entity_effect_value(&actor->creature, STATUS_FROG) == 0) {
        slot_or_roll = 0;
        for (; slot_or_roll < ACTOR_STATUS_SLOT_COUNT; slot_or_roll++) {
            if (actor->creature.status[slot_or_roll].type == STATUS_NONE) {
                break;
            }
        }
        if (slot_or_roll >= ACTOR_STATUS_SLOT_COUNT) {
            return TRAP_RESULT_RESTORE_CONTROL;
        }
        if (trap_ignores_luck == TRAP_TRIGGER_BY_STEP) {
            random_value = generate_random_value() & 0xFFFF;
            if (actor->creature.luck != 0) {
                slot_or_roll = random_value % actor->creature.luck;
            } else {
                slot_or_roll = 0;
            }
        } else {
            slot_or_roll = 0;
        }
        if (slot_or_roll < 0x40) {
            sprite = NODE_HEADER(actor)->sprite;
            if (sprite->flags & SPRITE_OFFSCREEN) {
                apply_frog_status_if_eligible(actor, 16);
                return TRAP_RESULT_KEEP_ACTION;
            }
            trap_result = TRAP_RESULT_PENDING;
            if (has_enough_available_nodes(2) != 0) {
                effect = alloc_flagged_object_node(NODE_SPRITE);
                effect->update_callback = apply_frog_status_after_delay;
                effect_body = NODE_BODY(effect);
                effect_body->owner = actor;
                effect_body->ticks = 12;
                spawn_vertical_particle_burst(
                    tile_origin(sprite->tile_x) | TILE_SIZE / 2,
                    tile_origin(sprite->tile_y) | TILE_SIZE / 2,
                    actor->creature.ground_height, step_trap_burst_parameters, 0);
                play_sound_if_enabled(AUDIO_FROG);
                g_dungeon_status.activity_counts.parts.pending_action_count++;
                return TRAP_RESULT_KEEP_ACTION;
            }
            return trap_result;
        }
        if (actor->creature.species == MONSTER_PLAYER) {
            display_trap_did_not_work_message();
        }
        return trap_result;
    }
    return trap_result;
}

/* Bump trap, for the player only: a roll against luck has the player shout, which wakes monsters in the room, else it
 * says the trap did not work (always for a frog). Returns 1. */
s32 spring_bump_trap(ActorRecord *actor) {
    s32 random_value;
    s32 remainder_value;
    s16 roll;

    if (actor->creature.species == MONSTER_PLAYER) {
        roll = 0;
        if (trap_ignores_luck == TRAP_TRIGGER_BY_STEP) {
            random_value = generate_random_value() & 0xFFFF;
            if (actor->creature.luck != 0) {
                remainder_value = random_value % actor->creature.luck;
                roll = remainder_value;
            }
        }

        if (get_entity_effect_value(&actor->creature, STATUS_FROG) != 0) {
            roll = 0xFF;
        }

        if (roll < 0x30) {
            dungeon_player_actor->actor.action_work.player.input_flags |= PLAYER_WAKE_DUE;
            g_dungeon_status.activity_counts.parts.pending_action_count += 1;
        } else if (actor->creature.species == MONSTER_PLAYER) {
            display_trap_did_not_work_message();
        }
    }
    return TRAP_RESULT_RESTORE_CONTROL;
}

/* Seal trap: a roll against luck tries to bind the actor's magic (never the player's), with curse burst and sound
 * when on screen. Returns 1. */
s32 spring_seal_trap(ActorRecord *actor, s16 unused_slot, s32 unused_slot_bits) {
    s16 roll;
    s32 random_value;
    s32 chance;
    SpriteFrameState *sprite;

    if (trap_ignores_luck == TRAP_TRIGGER_BY_STEP) {
        random_value = generate_random_value() & 0xFFFF;
        if (actor->creature.luck != 0) {
            roll = random_value % actor->creature.luck;
        } else {
            roll = 0;
        }
    } else {
        roll = 0;
    }
    if (roll < 0x30) {
        chance = STATUS_ROLL_SEAL;
        if (trap_ignores_luck != TRAP_TRIGGER_BY_STEP) {
            chance = STATUS_ROLL_FORCED;
        }
        try_apply_magic_bind_status(actor, chance, 16);

        sprite = NODE_HEADER(actor)->sprite;
        if (!(sprite->flags & SPRITE_OFFSCREEN)) {
            spawn_vertical_particle_burst(tile_origin(sprite->tile_x) | TILE_SIZE / 2,
                                          tile_origin(sprite->tile_y) | TILE_SIZE / 2,
                                          actor->creature.ground_height, chance_trap_burst_parameters, 0);
            play_sound_if_enabled(AUDIO_CURSE);
            return TRAP_RESULT_RESTORE_CONTROL;
        }
        return TRAP_RESULT_RESTORE_CONTROL;
    }

    if (actor->creature.species == MONSTER_PLAYER) {
        display_trap_did_not_work_message();
    }
    return TRAP_RESULT_RESTORE_CONTROL;
}

/* Set flag 0x40000000 on every record in the circular list. */
void flag_all_actors_for_ground_refresh(void) {
    ActorRecord *first_record;
    ActorRecord *record;

    record = &dungeon_player_actor->actor;
    first_record = record;
    do {
        record->creature.state_flags |= ACTOR_REFRESH_GROUND;
        record = NODE_BODY(record->creature.next_actor_header);
    } while (record != first_record);
}

/* Adds the amount to the ground height of every ground item and floor object on the tile. */
void adjust_tile_item_and_object_heights(s16 x, s16 y, s16 height_delta) {
    s32 entry_index;
    s32 first_x;
    s32 first_y;
    s32 second_x;
    s32 second_y;
    DungeonItemEntry *item;
    DungeonItemEntry *floor_object;
    DungeonItemPosition *item_position;
    DungeonFloorObjectPosition *object_position;

    entry_index = 0;
    first_x = x;
    first_y = y;
    while (entry_index < GROUND_ITEM_COUNT) {
        item_position = &dungeon_ground_item_positions[entry_index];
        item = &dungeon_ground_items[entry_index];
        if (item->kind != ITEM_KIND_NONE &&
            item_position->x == first_x &&
            item_position->y == first_y) {
            item_position->ground_height += height_delta;
        }
        entry_index++;
    }

    entry_index = 0;
    second_x = x;
    second_y = y;
    while (entry_index < FLOOR_OBJECT_COUNT) {
        floor_object = &floor_objects[entry_index];
        object_position = &dungeon_floor_object_positions[entry_index];
        if (floor_object->kind != ITEM_KIND_NONE &&
            object_position->x == second_x &&
            object_position->y == second_y) {
            object_position->ground_height += height_delta;
        }
        entry_index++;
    }
}

/* Updates the ground height of the items and floor objects that lie on a tile. */
void set_tile_item_and_object_heights(s16 x, s16 y, s16 ground_height) {
    DungeonItemPosition *item_position;
    DungeonItemEntry *item;
    DungeonFloorObjectPosition *object_position;
    DungeonItemEntry *floor_object;
    s32 entry_index;
    s32 first_x;
    s32 first_y;
    s32 second_x;
    s32 second_y;

    entry_index = 0;
    first_x = x;
    first_y = y;
    while (entry_index < GROUND_ITEM_COUNT) {
        item_position = &dungeon_ground_item_positions[entry_index];
        item = &dungeon_ground_items[entry_index];
        if (item->kind != ITEM_KIND_NONE && item_position->x == first_x && item_position->y == first_y) {
            item_position->ground_height = ground_height;
        }
        entry_index++;
    }

    entry_index = 0;
    second_x = x;
    second_y = y;
    while (entry_index < FLOOR_OBJECT_COUNT) {
        floor_object = &floor_objects[entry_index];
        object_position = &dungeon_floor_object_positions[entry_index];
        if (floor_object->kind != ITEM_KIND_NONE && object_position->x == second_x && object_position->y == second_y) {
            object_position->ground_height = ground_height;
        }
        entry_index++;
    }
}

/* Values of LongLivedTrapBody.state. */
enum GroundTrapState {
    /* The trap raises or lowers a five-by-five patch and moves its contents with the ground */
    GROUND_TRAP_DEFORM = 0,
    /* Keep the altered ground for 16 player turns, then start the shake and restoration timer */
    GROUND_TRAP_WAIT_TURNS = 1,
    /* After the wait, the trap restores the original tile and object heights and removes itself */
    GROUND_TRAP_RESTORE = 2,
};

/* LongLivedTrapBody.lowers_ground stores the terrain direction passed to create_uneven_ground_trap. */
enum UnevenGroundMode {
    GROUND_TRAP_RAISE = 0, /* Raise the ground around the upheaval trap */
    GROUND_TRAP_LOWER = 1, /* Reverse the height offsets and set the lowered-ground flag for the crack trap */
};

/* Animate a 5x5 tile patch to target heights, wait, then restore its initial heights. */
void update_uneven_ground_trap(struct dungeon_long_lived_trap_effect *effect) {
    MapGrid *grid;
    DungeonGenerationCell *tiles;
    s32 row;
    s32 column;
    s16 step;

    if (effect->state == GROUND_TRAP_DEFORM) {
        grid = &g_game_work.map;
        tiles = grid->cells;
        for (row = 0; row < 5; row++) {
            for (column = 0; column < 5; column++) {
                step = (effect->target[row][column] -
                        tiles[((row + effect->y) << grid->shiftX) + effect->x + column].height) /
                       effect->timer;
                tiles[((row + effect->y) << grid->shiftX) + effect->x + column].height += step;
                adjust_tile_item_and_object_heights(effect->x + column, effect->y + row, -step);
            }
        }

        flag_all_actors_for_ground_refresh();
        if (!(effect->timer & 7)) {
            play_sound_if_enabled(AUDIO_VIEW_SHAKE);
        }
        if (--effect->timer <= 0) {
            for (row = 0; row < 5; row++) {
                for (column = 0; column < 5; column++) {
                    tiles[((row + effect->y) << grid->shiftX) + effect->x + column].height =
                        effect->target[row][column];
                    set_tile_item_and_object_heights(effect->x + column, effect->y + row, -effect->target[row][column]);
                }
            }
            refresh_packed_grid_nibbles();
            g_dungeon_status.activity_counts.parts.pending_action_count--;
            dungeon_floor_flags &= ~FLOOR_NO_LANDING_SOUND;
            effect->state++;
        }
    } else if (effect->state == GROUND_TRAP_WAIT_TURNS) {
        if (g_dungeon_status.flags & TURN_PLAYER_ACTED) {
            if (--effect->delay <= 0) {
                g_dungeon_status.activity_counts.parts.pending_action_count++;
                effect->timer = 32;
                start_camera_shake(32, 8);
                effect->state++;
                dungeon_floor_flags |= FLOOR_NO_LANDING_SOUND;
            }
        }
    } else {
        grid = &g_game_work.map;
        tiles = grid->cells;
        for (row = 0; row < 5; row++) {
            for (column = 0; column < 5; column++) {
                step = (effect->initial[row][column] -
                        tiles[((row + effect->y) << grid->shiftX) + effect->x + column].height) /
                       effect->timer;
                tiles[((row + effect->y) << grid->shiftX) + effect->x + column].height += step;
                adjust_tile_item_and_object_heights(effect->x + column, effect->y + row, -step);
            }
        }

        if (!(effect->timer & 7)) {
            play_sound_if_enabled(AUDIO_VIEW_SHAKE);
        }
        if (--effect->timer <= 0) {
            for (row = 0; row < 5; row++) {
                for (column = 0; column < 5; column++) {
                    tiles[((row + effect->y) << grid->shiftX) + effect->x + column].height =
                        effect->initial[row][column];
                    set_tile_item_and_object_heights(effect->x + column, effect->y + row,
                                                     -effect->initial[row][column]);
                }
            }
            refresh_packed_grid_nibbles();
            g_dungeon_status.activity_counts.parts.pending_action_count--;
            if (effect->lowers_ground == GROUND_TRAP_RAISE) {
                dungeon_floor_flags &= ~(FLOOR_NO_LANDING_SOUND | FLOOR_GROUND_RAISED);
            } else {
                dungeon_floor_flags &= ~(FLOOR_NO_LANDING_SOUND | FLOOR_GROUND_LOWERED);
            }
            NODE_MARK_REMOVE(effect);
        }
        flag_all_actors_for_ground_refresh();
    }
}

/* Creates a dungeon object with two 5x5 value grids and sets its effect flags. */
ObjectNodeHeader *create_uneven_ground_trap(s32 center_x, s32 center_y, s16 unused_value, ActorRecord *unused_actor,
                                            s32 reverse_offset) {
    ObjectNodeHeader *object;
    LongLivedTrapBody *trap;
    s16 lower_ground;
    s32 row;
    s32 col;
    s32 offset;

    object = alloc_flagged_object_node(NODE_SPRITE);
    lower_ground = reverse_offset;
    if (object != NULL) {
        trap = NODE_BODY(object);
        object->update_callback = update_uneven_ground_trap;
        trap->x = center_x - 2;
        trap->y = center_y - 2;
        for (row = 0; row < 5; row++) {
            for (col = 0; col < 5; col++) {
                trap->initial[row][col] = -get_tile_base_height_at_coordinates(tile_origin(col + trap->x),
                                                                               tile_origin(row + trap->y));
                offset = random_dungeon_range_16(1, 3) << 5;
                trap->target[row][col] = offset;
                if (lower_ground != GROUND_TRAP_RAISE) {
                    trap->target[row][col] = -offset;
                }
                trap->target[row][col] += trap->initial[row][col];
            }
        }
        trap->delay = 16;
        trap->timer = 32;
        trap->lowers_ground = lower_ground;
        start_camera_shake(32, 8);
        if (trap->lowers_ground == GROUND_TRAP_RAISE) {
            dungeon_floor_flags |= FLOOR_NO_LANDING_SOUND | FLOOR_GROUND_RAISED;
        } else {
            dungeon_floor_flags |= FLOOR_NO_LANDING_SOUND | FLOOR_GROUND_LOWERED;
        }
        g_dungeon_status.activity_counts.parts.pending_action_count++;
    }
    return object;
}
/* Return success if a dual-grid floor effect is already active, otherwise start one at the record's tile. */
s32 spring_upheaval_trap(ActorRecord *actor) {
    SpriteFrameState *sprite;

    if (dungeon_floor_flags & (FLOOR_GROUND_LOWERED | FLOOR_GROUND_RAISED)) {
        return TRAP_RESULT_RESTORE_CONTROL;
    }
    sprite = NODE_HEADER(actor)->sprite;
    return create_uneven_ground_trap(sprite->tile_x, sprite->tile_y, actor->creature.ground_height,
                                     actor, GROUND_TRAP_RAISE) != NULL;
}

/* Return success if a dual-grid floor effect is already active, otherwise start the reversed one at the entity's tile. */
s32 spring_crack_trap(ActorRecord *entity) {
    SpriteFrameState *sprite;

    if (dungeon_floor_flags & (FLOOR_GROUND_LOWERED | FLOOR_GROUND_RAISED)) {
        return TRAP_RESULT_RESTORE_CONTROL;
    }
    sprite = NODE_HEADER(entity)->sprite;
    return create_uneven_ground_trap(
               sprite->tile_x,
               sprite->tile_y,
               entity->creature.ground_height,
               entity,
               GROUND_TRAP_LOWER) != NULL;
}

/* spring_rust_trap uses passed_roll_mask to record which equipment rolls succeeded. */
enum RustTriggerFlags {
    RUST_WEAPON_TRIGGERED = 1, /* Report the weapon result even when protection prevents a reduction */
    RUST_SHIELD_TRIGGERED = 2, /* Report the shield result even when protection prevents a reduction */
};

/* spring_rust_trap uses rustproof_mask to mark equipped items immune to loss of strength. */
enum RustProtectionFlags {
    RUST_WEAPON_PROTECTED = 1, /* Spare the Gold Sword and weapons outside the sword category */
    RUST_SHIELD_PROTECTED = 2, /* Spare wood and diamond shields and the shield types from leather through mirror */
};

/* Rust trap: unless rustproof, rolls against luck to lower the weapon's and the shield's value by one (some are
 * immune), and tells a party member. Returns 1. */
s32 spring_rust_trap(ActorRecord *actor) {
    s32 shield_random;
    s32 weapon_random;
    u8 *after_shield_name;
    u8 *after_weapon_name;
    void *message_start;
    s32 subtype_byte;
    u8 *text_cursor;
    s16 rustproof_mask;
    s16 passed_roll_mask;
    s32 shield_subtype;
    DungeonItemEntry *weapon;
    DungeonItemEntry *shield;
    SpriteFrameState *sprite;

    passed_roll_mask = 0;
    rustproof_mask = 0;
    if (is_actor_equipment_rustproof(actor) == 0) {
        s16 roll;
        s32 random_mod;
        weapon = actor->creature.weapon;
        if (weapon != NULL) {

            rustproof_mask = RUST_WEAPON_PROTECTED;
            if (weapon->kind == ITEM_KIND_SWORD) {
                s32 is_gold_sword;

                is_gold_sword = weapon->subtype == ITEM_GOLD_SWORD;
                rustproof_mask = is_gold_sword;
            }
            if (trap_ignores_luck == TRAP_TRIGGER_BY_STEP) {
                weapon_random = generate_random_value() & 0xFFFF;
                if (actor->creature.luck != 0) {
                    random_mod = weapon_random % actor->creature.luck;
                    roll = random_mod;
                } else {
                    roll = 0;
                }
            } else {
                roll = 0;
            }
            if (roll < 0x40) {
                if (!(rustproof_mask & RUST_WEAPON_PROTECTED)) {
                    if (weapon->amount >= -0x62) {
                        weapon->amount--;
                    }
                }
                passed_roll_mask = RUST_WEAPON_TRIGGERED;
            }
        }
        shield = actor->creature.shield;
        if (shield != NULL) {

            shield_subtype = shield->subtype;
            subtype_byte = shield_subtype & 0xFF;
            if ((subtype_byte == ITEM_WOOD_SHIELD) || (subtype_byte == ITEM_DIAMOND_SHIELD) ||
                (shield_subtype >= ITEM_LEATHER_SHIELD && shield_subtype <= ITEM_MIRROR_SHIELD)) {
                rustproof_mask |= RUST_SHIELD_PROTECTED;
            }
            if (trap_ignores_luck == TRAP_TRIGGER_BY_STEP) {
                shield_random = generate_random_value() & 0xFFFF;
                if (actor->creature.luck != 0) {
                    random_mod = shield_random % actor->creature.luck;
                    roll = random_mod;
                } else {
                    roll = 0;
                }
            } else {
                roll = 0;
            }
            if (roll < 0x40) {
                if (!(rustproof_mask & RUST_SHIELD_PROTECTED)) {
                    if (shield->amount >= -0x62) {
                        shield->amount--;
                    }
                }
                passed_roll_mask |= RUST_SHIELD_TRIGGERED;
            }
        }
    }
    if (actor->creature.property_flags & ACTOR_PARTY_MEMBER) {
        if (passed_roll_mask == 0) {
            display_trap_did_not_work_message();
        } else {
            message_start = get_unused_text_buffer();
            text_cursor = message_start;
            if (passed_roll_mask & RUST_WEAPON_TRIGGERED) {
                after_weapon_name = append_item_name_with_affixes(actor->creature.weapon, text_cursor);
                if (!(rustproof_mask & RUST_WEAPON_PROTECTED)) {
                    text_cursor = expand_text_control_codes(trap_first_item_reduced_text, after_weapon_name);
                } else {
                    text_cursor = expand_text_control_codes(trap_first_item_unchanged_text, after_weapon_name);
                }
                if (passed_roll_mask & RUST_SHIELD_TRIGGERED) {
                    text_cursor = write_text_byte_and_advance(SCRIPT_OP_NEW_LINE, text_cursor);
                }
            }
            if (passed_roll_mask & RUST_SHIELD_TRIGGERED) {
                after_shield_name = append_item_name_with_affixes(actor->creature.shield, text_cursor);
                if (!(rustproof_mask & RUST_SHIELD_PROTECTED)) {
                    text_cursor = expand_text_control_codes(trap_second_item_reduced_text, after_shield_name);
                } else {
                    text_cursor = expand_text_control_codes(trap_second_item_unchanged_text, after_shield_name);
                }
            }
            clear_byte_and_advance(text_cursor);
            display_text_with_fullwidth_adjustment(message_start);
        }
    }
    if (passed_roll_mask != 0) {
        sprite = NODE_HEADER(actor)->sprite;
        if (!(sprite->flags & SPRITE_OFFSCREEN)) {
            spawn_randomized_particle_burst(tile_origin(sprite->tile_x) | TILE_SIZE / 2,
                                            tile_origin(sprite->tile_y) | TILE_SIZE / 2, actor->creature.ground_height,
                                            0xC0C040, BLEND_ADD, BURST_SOUND_OFF);
            play_sound_if_enabled(AUDIO_HARM);
        }
    }
    return TRAP_RESULT_RESTORE_CONTROL;
}

typedef MonsterFactory SpawnFunc;

/* Initial retries_left for placing one monster in the den room. */
#define MONSTER_DEN_TILE_RETRIES 0xF /* Retry random room tiles after the first attempt until a free spot is found */

/* MonsterDenEventBody.state tracks the monster den event. */
enum MonsterDenState {
    MONSTER_DEN_SPAWN = 0, /* Try to spawn the den monsters in the current room and start the delay */
    MONSTER_DEN_ANNOUNCE = 1, /* Wait, announce the den, shake the camera and play the impact cue */
    MONSTER_DEN_FINISH = 2, /* After the delay restart music, clear the floor entry and remove the event */
};

/* Spawns and levels monster den monsters, then advances the event delays and cleanup. */
void update_monster_den_sequence(MonsterDenEventBody *den_event) {
    u16 tile_flags;
    s16 area_index;
    s16 state;
    u16 old_state;
    s32 delay;
    u8 y;
    u8 spawn_x;
    s32 roll_experience_or_below;
    s32 attempts_minus_one;
    s16 retries_left;
    s32 monster_level;
    s32 monster_type;
    MonsterResourceSlot *resource_slot;
    DungeonRoom *area;
    FloorMonsterSpawn *monster_entry;
    ActorRecord *monster;
    u32 *next_level_xp;
    DungeonRoom *areas;

    state = den_event->state;
    if (state == MONSTER_DEN_SPAWN) {
        s8 area_byte;

        area_byte = reference_tile_object.room_index;
        area_index = area_byte;
        if (area_byte >= 0) {
            attempts_minus_one = floor_objects[den_event->entry_index].amount;
            if (attempts_minus_one >= 0) {
                do {
                    if (has_enough_available_nodes(3) == 0) {
                        floor_objects[den_event->entry_index].amount -= attempts_minus_one;
                        return;
                    }

                    roll_experience_or_below = generate_random_value();
                    monster_entry = &g_dungeon_status.monster_spawn_table[(roll_experience_or_below >> 1) &
                                                                          FLOOR_SPAWN_INDEX_MASK];
                    monster_type = monster_entry->species;
                    monster_level = monster_entry->level;
                    resource_slot = find_or_retain_sprite_resource_slot(monster_type, MONSTER_SLOT_FLOOR);
                    if (resource_slot != NULL) {
                        u32 *experience_table;
                        areas = dungeon_rooms;
                        area = (&areas[area_index]);
                        for (retries_left = MONSTER_DEN_TILE_RETRIES; retries_left >= 0; retries_left--) {
                            spawn_x = random_dungeon_range_16(0, (u16)(area->w - 1));
                            y = random_dungeon_range_16(0, (u16)(area->h - 1));
                            spawn_x += area->x;
                            y += area->y;
                            if (get_offset_map_cell_value_and_flags(spawn_x - 1, y, MAP_DIR_POS_X, &tile_flags) !=
                                    CELL_KIND_EMPTY &&
                                (tile_flags & (TILE_OCCUPANT_COUNT_MASK | TILE_BLOCKED | TILE_HOVER_ONLY)) == 0) {
                                break;
                            }
                        }

                        if (retries_left >= 0) {
                            s16 spawn_species;

                            entity_spawn_variant_code = 1;
                            spawn_species = monster_type;
                            monster = load_monster_code_module(spawn_species, resource_slot, MONSTER_MODULE_WAIT)(
                                MONSTER_SPAWN_WILD, spawn_x, y, -0x400);
                            if (monster != NULL) {
                                retain_spawn_resource(spawn_species, MONSTER_SLOT_FLOOR);
                                init_monster_from_stats(monster, spawn_species);
                                monster->creature.town_monster_slot = generate_random_value();
                                monster->creature.ai_mode = FAMILIAR_USES_ALL;

                                experience_table = level_experience_table;
                                roll_experience_or_below = experience_table[monster_level];
                                experience_table++;
                                monster->creature.experience = roll_experience_or_below;
                                roll_experience_or_below = (u32)roll_experience_or_below <
                                                           experience_table[monster->creature.level];
                                if (roll_experience_or_below == 0) {
                                    next_level_xp = experience_table;
                                    do {
                                        raise_entity_level(monster, LEVEL_UP_NO_MESSAGE);
                                    } while (next_level_xp[monster->creature.level] <=
                                             monster->creature.experience);
                                }
                                monster->action_id = ACTOR_STATE_FALL;
                                monster->action_callback.handler = NULL;
                                monster->creature.state_flags &= ~(ACTOR_GROUNDED | ACTOR_HOVERING);
                                monster->height_offset.w.i -= 512;
                            }
                        }
                    }

                    attempts_minus_one--;
                } while (attempts_minus_one >= 0);
            }
        }
        old_state = den_event->state;
        delay = 10;
        den_event->delay_timer = delay;
                 /* The timer is stored before the state is advanced, as the original does. */
        den_event->state = old_state + 1;
    } else if (state == MONSTER_DEN_ANNOUNCE) {
        den_event->delay_timer--;
        if (den_event->delay_timer >= 0) {
            return;
        }
        display_formatted_context_message(&monster_den_spawn_text);
        start_camera_shake(12, 0x18);
        play_sound_if_enabled(AUDIO_IMPACT_2);
        old_state = den_event->state;
        delay = 16;
        den_event->delay_timer = delay;
                 /* The timer is stored before the state is advanced, as the original does. */
        den_event->state = old_state + 1;
    } else {
        den_event->delay_timer--;
        if (den_event->delay_timer < 0) {
            load_sound_stream_and_sound_set(0, SOUND_SET_DUNGEON);
            SD_Call(AUDIO_PLAY_SEQUENCE);
            CLEAR_ITEM_ENTRY(&floor_objects[den_event->entry_index]);
            g_dungeon_status.activity_counts.parts.pending_action_count -= 1;
            NODE_MARK_REMOVE(den_event);
        }
    }
}

/* Springs a monster den for the player, keeping the floor to 32 monsters; returns 0 if it cannot start. Others get
 * 1. */
s32 spring_monster_den_trap(ActorRecord *actor, s16 entry_index) {
    s32 result;
    DungeonItemEntry *entry;
    DungeonItemEntry *entries;
    DungeonGlobalStatus *dungeon_status;
    ObjectNodeHeader *node;
    int enough_nodes;

    if (actor->creature.species != MONSTER_PLAYER) {
        return TRAP_RESULT_RESTORE_CONTROL;
    } else {
        dungeon_status = &g_dungeon_status;
        entries = floor_objects;
        entry = entries + entry_index;
        if ((s16)(dungeon_status->monster_count + entry->amount) >= FLOOR_MONSTER_OVER_LIMIT) {
            entry->amount = FLOOR_MONSTER_LIMIT - dungeon_status->monster_count;
        }

        result = has_enough_available_nodes(entry->amount + 1);
        enough_nodes = result != 0;
        if (enough_nodes) {
            node = alloc_flagged_object_node(NODE_SPRITE);
            if (node != NULL) {
                MonsterDenEventBody *den_event = NODE_BODY(node);
                node->update_callback = update_monster_den_sequence;
                den_event->entry_index = entry_index;
                dungeon_status->activity_counts.parts.pending_action_count += 1;
                SD_Call(AUDIO_FADE_SEQUENCE_FAST);
            }
            result = node != NULL;
        } else {
            result = TRAP_RESULT_PENDING;
        }
    }

    return result;
}
