#include "dungeon/player.h"
#include "dungeon/system.h"
#include "dungeon/data.h"
#include "common.h"
#include "slus/gp_d92c_owned.h"
#include "dungeon/item/actor_target.h"
#include "engine/audio/sequence.h"
#include "dungeon/item.h"
#include "dungeon/effect.h"
struct PulsingEffectWork;
#include "dungeon/item/message/text.h"
#include "dungeon/system/random.h"

#include "dungeon/item/message/buffer.h"
#include "shared/actor_status_ids.h"
#include "sdk/libgte.h"
#include "shared/actor_status_flags.h"
#include "dungeon/level/floor_flags.h"
#include "dungeon/level/map_cell_flags.h"
#include "shared/action_log_codes.h"
#include "engine/graphics.h"
#include "dungeon/system/util.h"
#include "dungeon/system/restore_actor_script_data.h"
#include "dungeon/menu.h"
#include "dungeon/system.h"
#include "engine/node/allocation.h"
#include "dungeon/player/state.h"
#include "engine/object.h"
#include "engine/script.h"
#include "engine/menu.h"
#include "dungeon/item/state.h"
#include "engine/entity.h"
#include "engine/scene.h"
#include "sdk/libc.h"
#include "sdk/libgpu.h"
#include "sdk/libgpu_types.h"
#include "sdk/libgpu_packets.h"
#include "slus.h"
#include "dungeon/actor.h"
#include "dungeon/actor/effect.h"
#include "dungeon/data.h"
#include "dungeon/player/object.h"
#include "dungeon/level/movement_limits.h"

/* Increment the counter up to 32 and report whether it advanced. */
s16 increment_bounded_counter(void) {
    if (temporary_actor_count < 0x20) {
        temporary_actor_count++;
        return 1;
    }
    return 0;
}

/* Decrement the counter if it is nonzero. */
void decrement_bounded_counter(void) {
    if (temporary_actor_count != 0) {
        temporary_actor_count--;
    }
}
#include "shared/sys_flags.h"
#include "shared/game_state.h"

/* Send the low 16 bits of the value to SD_Call as a sound command and return its result; while a log is restored do
 * nothing and return 0. */
s32 play_sound_if_enabled(s32 query_value) {
    s32 result;

    if (GAME_STATE->log.head.flags & LOG_RESTORE) {
        result = 0;
    } else {
        result = SD_Call(query_value & 0xFFFF);
    }
    return result;
}

/* When enabled, uppercase a fullwidth Latin letter after the ASCII prefix and process the text. */
s32 display_text_with_fullwidth_adjustment(s8 *text) {
    s8 *cursor;
    u8 trail_byte;

    if (!(GAME_STATE->log.head.flags & LOG_RESTORE)) {
        cursor = text;
        if (*text > 0) {
            do {
                cursor += 1;
            } while (*cursor > 0);
        }
        if ((u8)cursor[0] == 0x82) {
            trail_byte = cursor[1];
            if ((u32) ((trail_byte + 0x7F) & 0xFF) < 0x1AU) {
                cursor[1] = trail_byte - 0x21;
            }
        }
        return queue_pool_service_script(text);
    }
    return 0;
}

/* Return the first of three entries matching the target's group, or -1. */
s16 find_ability_slot_by_group(ActorRecord *actor, s16 ability_id) {
    s32 index;

    for (index = 0; index < 3; index++) {
        u8 value = actor->creature.abilities[index].id;

        if (value != 0 && (ability_id - 1) / 3 == (value - 1) / 3) {
            return index;
        }
    }
    return -1;
}
#include "shared/game_work.h"
#include "shared/object_flags.h"

/* Fades and pulses the effect, restoring the linked primitive when the fade ends. */
void update_pulsing_effect_brightness(PulsingEffectWork *effect, ObjectPosition *unused_position, SpriteFrameState *render_state)
{
    s32 fade_step;
    s32 brightness;
    s32 pulse_scale;
    u16 tilt;
    SpriteFrameState *linked_prim;
    GameWork *global_state = &g_game_work;

    if (effect->phase == 0) {
        if (global_state->frame_counter & 1) {
            brightness = effect->brightness >> 1;
        } else {
            effect->brightness =
                effect->brightness + (192 - effect->brightness) / effect->timer;
            brightness = (u8)effect->brightness;
        }
        render_state->color.c.r = render_state->color.c.g = render_state->color.c.b = brightness;

        effect->timer--;
        if (effect->timer <= 0) {
            effect->timer = 16;
            effect->phase++;
        }
    } else {
        if (global_state->frame_counter & 1) {
            render_state->color.word = 0;
        } else {
            fade_step = effect->brightness / effect->timer;
            effect->brightness -= fade_step;
            brightness = (u8)effect->brightness;
            render_state->color.c.r = render_state->color.c.g = render_state->color.c.b =
                brightness;
        }

        effect->timer--;
        if (effect->timer <= 0) {
            linked_prim = NODE_HEADER(effect->target)->sprite;
            linked_prim->color.c.r = COLOR_NEUTRAL_LEVEL;
            linked_prim->color.c.g = COLOR_NEUTRAL_LEVEL;
            linked_prim->color.c.b = COLOR_NEUTRAL_LEVEL;
            NODE_MARK_REMOVE(effect);
            return;
        }
    }

    effect->tick++;
    pulse_scale = (rsin(effect->tick << 9) >> 4) + 0x1000;
    render_state->scale_x = pulse_scale;
    render_state->scale_y = pulse_scale;

    tilt = -0x40;
    if (effect->tick & 1) {
        tilt = 64;
    }
    render_state->angle_z = tilt;

    brightness = ((effect->tick & 3) << 4) + 64;
    linked_prim = NODE_HEADER(effect->target)->sprite;
    linked_prim->color.c.r = brightness;
    linked_prim->color.c.g = brightness;
    linked_prim->color.c.b = brightness;
}
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "m2c_compat.h"

#include "engine/node/registration.h"
#include "dungeon/effect/screen.h"

/* Creates a pulsing ellipse sprite for the given actor on the given position and plays its sound. Returns the node,
 * or 0 if none. */
void *create_textured_ellipse_effect(ObjectPosition *position, ActorRecord *state_value) {
    GpuRectBuffer resource_params;
    ObjectNodeHeader *object;
    SpriteFrameState *render_data;
    PulsingEffectWork *state_data;

    object = allocate_list_node(NODE_WITH_SPRITE | NODE_EVICTABLE, &scene_object_list_anchor.next);
    if (object != NULL) {
        object->update_callback = &update_pulsing_effect_brightness;
        register_node(object, project_sprite_chain);
        render_data = object->sprite;
        object->position = position;
        render_data->source = &pulsing_effect_ellipse_commands;
        render_data->scale_x = render_data->scale_y = ONE;
        state_data = NODE_BODY(object);
        state_data->target = state_value;
        state_data->timer = 4;
        resource_params.words[0] = RECT_WORD(0x340, 0x180);
        resource_params.words[1] = RECT_WORD(0x40, 0x40);
        draw_textured_ellipse(&pulsing_effect_ellipse_parameters, &resource_params, 1, 0);
        play_sound_if_enabled(0x60F);
    }
    return object;
}

/* Interpolate effect values, hold briefly, then fade the colors and mark completion. */
void update_effect_position_and_scale_transition(FloorLabelTransitionBody *transition, ObjectPosition *position, SpriteFrameState *sprite) {
    s16 divisor;
    s16 state;
    u16 level;

    state = transition->phase;
    if (state == 0) {
        position->x.w.i += (transition->target_x - position->x.w.i) / transition->ticks_left;

        level = sprite->scale_x;
        divisor = transition->ticks_left;
        sprite->scale_x =
            level + ((ONE - level) / divisor);

        transition->ticks_left--;
        if (transition->ticks_left <= 0) {
            transition->ticks_left = 0x30;
            sprite->scale_x = ONE;
            transition->phase++;
        }
    } else if (state == 1) {
        if (g_game_work.pressed_buttons != 0) {
            transition->ticks_left = 0;
        }

        transition->ticks_left--;
        if (transition->ticks_left <= 0) {
            transition->ticks_left = 0x20; transition->phase++;
        }
    } else {
        sprite->color.c.b -= sprite->color.c.b / transition->ticks_left;
        sprite->color.c.g -= sprite->color.c.g / transition->ticks_left;
        sprite->color.c.r -= sprite->color.c.r / transition->ticks_left;

        transition->ticks_left--;
        if (transition->ticks_left <= 0) {
            NODE_MARK_REMOVE(transition);
        }
    }
}
#include "shared/dungeon_floor.h"
#include "shared/tile_object.h"
#include "shared/record_ptrs.h"

/* Returns 0 in scripts, playback, with the menu blocked or with an awake enemy that has MP within 4 tiles of the
 * player; else 1. Always 1 on a restore. */
s32 check_fast_turn_allowed(void) {
    u16 buttons;
    SpriteFrameState *origin_coords;
    ActorRecord **entry_addr;
    ActorRecord *entry;
    ActorRecord *first_entry;
    SpriteFrameState *entry_coords;

    entry_addr = &dungeon_player_actor;
    buttons = GAME_STATE->log.head.flags;
    entry = *entry_addr;
    if (buttons & LOG_RESTORE) {
        return 1;
    }
    if (buttons & (LOG_SCRIPTED_SCENE | LOG_PLAYBACK)) {
        return 0;
    }
    if (dungeon_floor_flags & FLOOR_MENU_BLOCKED) {
        return 0;
    }

    origin_coords = &reference_tile_object;
    first_entry = entry;
    do {
        if (!(entry->creature.state_flags & (ACTOR_MP_EMPTY | ACTOR_ASLEEP | ACTOR_PLAYER_SIDE))) {
            s32 x_distance;
            s32 y_distance;

            entry_coords = NODE_HEADER(entry)->sprite;
            x_distance = abs(origin_coords->tile_x - entry_coords->tile_x);
            if (x_distance < 5) {
                y_distance = abs(origin_coords->tile_y - entry_coords->tile_y);
                if (y_distance < 5) {
                    return 0;
                }
            }
        }
        entry = NODE_BODY(entry->creature.next_actor_header);
    } while (entry != first_entry);

    return 1;
}
#include "modules/dungeon_engine_dungeon_util_fragment_c05e4.h"
#include "shared/dungeon_status.h"

/* Store the dungeon turn counter in its retained word. */
void store_dungeon_turn_counter(void) {
    GAME_STATE->saved_turn_counter = g_dungeon_status.turn_counter;
}

/* Advance the counter and mark completion at 16 ticks, decrementing the global count. */
void finish_pending_action_after_delay(TimedStatusObjectBody *counter) {
    counter->tick_count++;
    if (counter->tick_count >= 0x10) {
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        NODE_MARK_REMOVE(counter);
    }
}


/* Creates a timer object and counts it as a pending action; finish_pending_action_after_delay ends both. */
void create_pending_action_delay(void) {

    allocate_flagged_object_node(0)->update_callback = &finish_pending_action_after_delay;
    g_dungeon_status.activity_counts.parts.pending_action_count += 1;
}
#include "shared/entity.h"



/* Applies damage capped to leave one HP and displays the hit effect when applicable. */
void apply_poison_damage(ActorRecord *entity, ObjectPosition *effect_pos) {
    s32 current_hp;
    s32 rounded_hp;
    s32 damage;
    u8 max_hp;

    if ((entity->creature.state_flags & ACTOR_POISONED) && ((entity->creature.hp + entity->creature.hp_delta) >= 2)) {
        max_hp = entity->creature.max_hp;
        rounded_hp = max_hp + 0xF;
        entity->creature.movement_facing = entity->creature.facing + ANGLE_HALF_TURN;
        if (rounded_hp < 0) {
            rounded_hp = max_hp + 0x1E;
        }
        damage = rounded_hp >> 4;
        current_hp = entity->creature.hp + entity->creature.hp_delta;
        if ((current_hp - damage) <= 0) {
            damage = current_hp - 1;
        }
        if (damage != 0) {
            entity->creature.state_flags &= ~ACTOR_HURT_BY_EFFECT;
            if (!(NODE_HEADER(entity)->sprite->flags & SPRITE_OFFSCREEN)) {
                create_actor_value_popup(POPUP_NUMBER | 3, entity, damage, 0);
                entity->creature.hp_delta -= damage;
                spawn_randomized_particle_burst(effect_pos->x.w.i, effect_pos->y.w.i, effect_pos->z.w.i - 8, 0x802080, BLEND_ADD,
                    1);
                return;
            }
            entity->creature.hp -= damage;
        }
    }
}

#include "shared/dungeon_item_entries.h"

/* Puts the item on the floor at or near the actor's tile, or loses it when there is no room, clears its item slot and
 * ends one pending action. */
void place_actor_item(ActorRecord *actor, struct DungeonItemEntry *item) {
    ObjectPosition *object;

    object = NODE_HEADER(actor)->position;
    place_item_at_valid_floor_position((u16)object->x.w.i >> TILE_SHIFT,
                  (u16)object->y.w.i >> TILE_SHIFT,
                  object->z.w.i,
                  lookup_item_category_mapped_value(item->kind, item->subtype), item);
    play_sound_if_enabled(AUDIO_PUT_DOWN);
    clear_item_slot(item);
    g_dungeon_status.activity_counts.parts.pending_action_count--;
}


/* Advance a rectangle's right edge toward 320 and queue it for rendering. */
s32 draw_expanding_screen_rectangle(ExpandingScreenRectangleBody *body, ObjectPosition *unused_position, SpriteFrameState *unused_sprite) {
    s16 frames_left;
    DisplayFlatPacket *quad;
    DR_MODE *draw_mode;
    GpuContext *render_ctx;
    GpuContext **render_ctx_ref;

    render_ctx = g_game_work.draw_buffer;
    draw_mode = render_ctx->packetCursor;
    render_ctx->packetCursor = draw_mode + 1;
    quad = g_game_work.draw_buffer->packetCursor;
    g_game_work.draw_buffer->packetCursor = quad + 1;
    render_ctx_ref = &g_game_work.draw_buffer;
    SetDrawMode(draw_mode, 0, 0, body->tpage, 0);
    /* The color and command share a word. SetPolyF4 sets the command byte below. */
    quad->color.word = body->color;
    SetPolyF4((POLY_F4 *)quad);
    SetSemiTrans(quad, 1);
    /* The two left corners are stored as whole words. */
    quad->xy2.word = 0xE00000;
    quad->xy0.word = 0;
    quad->xy1.parts.y = 0;
    quad->xy3.parts.y = 0xE0;
    frames_left = --body->frames_left;
    if (frames_left > 0) {
        s32 x_delta = 0x140 - body->right_x;
        body->right_x += x_delta / frames_left;
    } else {
        body->frames_left = 0;
        body->right_x = 0x140;
    }
    quad->xy1.parts.x = quad->xy3.parts.x = body->right_x;
    AddPrim(&(*render_ctx_ref)->orderTag[body->order_index], quad);
    AddPrim(&(*render_ctx_ref)->orderTag[body->order_index], draw_mode);
    return 0;
}


/* If the floor exit's screen rectangle exists, sets it to full white with subtractive blending and order index 1. */
void configure_shared_fade_primitive(void) {
    ExpandingScreenRectangleBody *settings;

    if (floor_exit_screen_rectangle != NULL) {
        settings = NODE_BODY(floor_exit_screen_rectangle);
        settings->color = 0xFFFFFF;
        settings->tpage = 0x40;
        settings->order_index = 1;
    }
}


/* Create the expanding screen rectangle, drawn by draw_expanding_screen_rectangle, with six frames to run. Return it,
 * or 0 if no node. */
void * create_expanding_screen_rectangle(void) {
    ObjectNodeHeader *object;
    ExpandingScreenRectangleBody *object_data;

    object = allocate_flagged_object_node(0);
    if (object != 0) {
        register_node(object, &draw_expanding_screen_rectangle);
        object_data = NODE_BODY(object);
        object_data->frames_left = 6;
        object_data->order_index = 0x10;
    }
    return object;
}

/* Advance the timed ramp to 255 and update completion and shutdown flags. */
void advance_timed_intensity_ramp(GrayscaleRampBody *ramp) {
    s16 ticks_left;

    ticks_left = --ramp->ticks_left;
    if (ticks_left > 0) {
        ramp->intensity += (0xFF - ramp->intensity) / ticks_left;
    } else {
        ramp->intensity = 0xFF;
        ramp->ticks_left = 0;
        dungeon_floor_flags |= FLOOR_SCENE_COVERED;
    }
    if (!(dungeon_floor_flags & FLOOR_MAP_BACKDROP)) {
        dungeon_floor_flags &= ~FLOOR_SCENE_COVERED;
        /* BYTES: the two marks form one statement; written apart, the header flags are loaded before the floor flags are stored. */
        do {
            NODE_MARK_REMOVE(ramp);
        } while (0);
    }
}
#include "shared/gpu_packets.h"

/* Queue a full-screen grayscale quad with its draw mode at the input ordering index. */
s32 draw_fullscreen_grayscale_quad(GrayscaleRampBody *ramp, ObjectPosition *unused_position, SpriteFrameState *unused_sprite) {
    GpuContext *arena;
    DR_MODE *draw_mode;
    DisplayFlatPacket *quad;
    s16 color;

    arena = g_game_work.draw_buffer;
    draw_mode = arena->packetCursor;
    arena->packetCursor = draw_mode + 1;
    arena = g_game_work.draw_buffer;
    quad = arena->packetCursor;
    arena->packetCursor = quad + 1;

    SetDrawMode(draw_mode, 0, 0, 0x40, 0);

    color = ramp->intensity;
    quad->color.word = color | (color << 8) | (color << 16);
    SetPolyF4((POLY_F4 *)quad);
    SetSemiTrans(quad, 1);

    quad->xy1.word = 0x140;
    quad->xy0.word = 0;
    quad->xy2.word = 0xE00000;
    quad->xy3.word = 0xE00140;

    AddPrim(&g_game_work.draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE + ramp->order_index], quad);
    AddPrim(&g_game_work.draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE + ramp->order_index], draw_mode);
    return 0;
}



/* Creates a full-screen grayscale quad that ramps over 8 ticks, drawn at the given order index. Returns the node, or
 * 0 if none. */
void *create_fullscreen_grayscale_ramp(s16 initialValue) {
    ObjectNodeHeader *object;
    GrayscaleRampBody *objectState;

    object = allocate_flagged_object_node(0);
    if (object != NULL) {
        object->update_callback = &advance_timed_intensity_ramp;
        register_node(object, &draw_fullscreen_grayscale_quad);
        objectState = NODE_BODY(object);
        objectState->ticks_left = 8;
        objectState->order_index = initialValue;
    }
    return object;
}



/* Builds and displays an item message with the selected phrase and entity name. */
void show_item_feeding_or_hit_message(struct ActorRecord *entity, struct DungeonItemEntry *item, s32 message_kind) {
    void *message;

    message = get_unused_text_buffer();
    if ((s16)message_kind == 0x15) {
        clear_byte_and_advance(append_sixteen_frame_wait(expand_text_control_codes(fullwidth_period,
            append_entity_display_text(entity, expand_text_control_codes(dungeon_item_fed_first_infix_message,
                append_item_name_with_value(item, message))))));
    } else {
        clear_byte_and_advance(append_sixteen_frame_wait(expand_text_control_codes(fullwidth_period,
            append_entity_display_text(entity, expand_text_control_codes(dungeon_item_hits_infix_message,
                append_item_name_with_value(item, message))))));
    }
    display_text_with_fullwidth_adjustment(message);
}

#include "dungeon/item/message.h"


void display_actor_item_status_message(struct ActorRecord *actor, struct DungeonItemEntry *item) {
    void *original_value;
    void *current_value;
    void *adjusted_value;

    adjusted_value = append_item_name_with_value(item, current_value = get_unused_text_buffer());
    original_value = current_value;
    current_value = adjusted_value;
    clear_byte_and_advance(append_sixteen_frame_wait(expand_text_control_codes(fullwidth_period,
        append_entity_display_text(actor, expand_text_control_codes(dungeon_item_fed_second_infix_message, current_value)))));
    display_text_with_fullwidth_adjustment(original_value);
}





/* Passes dungeon_trap_did_not_work_message to display_formatted_context_message by address. */
void display_trap_did_not_work_message(void) {
    display_formatted_context_message(dungeon_trap_did_not_work_message);
}



/* Returns an actor's status label: for monsters, empty MP and then unawareness of the player come first, otherwise
 * the active status with the highest ID up to 14. */
char *select_status_text(ActorRecord *actor) {
    s32 state_result;
    s32 state_index;
    s32 special_index;
    char *selected_value;

    if (actor->creature.species != 0) {
        if (actor->creature.mp == 0) {
            selected_value = empty_mp_actor_status_label;
            return selected_value;
        }
        if (!(actor->creature.state_flags & ACTOR_PLAYER_AWARE)) {
            selected_value = unaware_actor_status_label;
            return selected_value;
        }
    }
    state_index = 14;
    special_index = 7;
    for (; state_index >= 0; state_index--) {
        state_result = get_entity_effect_value(&actor->creature, (s8)state_index);
        if (state_result > 0) {
            if (state_index == special_index) {
                selected_value = positive_status_7_label;
                return selected_value;
            }
        }
        if (state_result != 0) {
            selected_value = actor_status_label_table[state_index];
            return selected_value;
        }
    }
    selected_value = actor_status_label_table[0];

    return selected_value;
}

#include "dungeon/level/unlink_entity_node_api.h"
#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"
#include "dungeon/player/familiar_record.h"



/* Gives up an item's familiar: updates its town record, takes it off the floor if out and clears the item. Returns
 * its town or familiar slot. */
s32 release_familiar_and_clear_item(DungeonItemEntry *handle, s32 extra_cleanup)
{
    s32 sound_mode;
    s32 index;
    void **object_slot;
    void **object_table;
    ActorRecord *object;
    SpriteFrameState *owner;
    u8 sound_x;
    u8 sound_y;

    object_table = familiar_record_slots;
    index = handle->flags & FAMILIAR_RECORD_MASK;
    object_slot = &object_table[index];
    object = *object_slot;
    *object_slot = 0;
    index = object->creature.town_monster_slot;

    if (index < TOWN_MONSTER_COUNT) {
        object->creature.taken_from_hut = 0;
        build_entity_slot_snapshot(&GAME_STATE->town_monsters[index], object);
    }

    if (handle->flags & ITEM_IN_USE) {
        index = find_player_familiar_slot(object);
        if (index >= 0) {
            dungeon_player_actor->tail.player.familiars[index] = 0;
            ((PlayerRecord *)dungeon_player_actor)->familiar_items[index] = 0;
        }

        if (get_entity_effect_value(&object->creature, STATUS_NO_TILE_OCCUPANCY) == 0) {
            owner = NODE_HEADER(object)->sprite;
            sound_x = owner->tile_x;
            sound_y = owner->tile_y;
            sound_mode = TILE_OTHER_SIDE_COUNT_MASK;
            if (object->creature.state_flags & ACTOR_PLAYER_SIDE) {
                sound_mode = TILE_PLAYER_SIDE_COUNT_MASK;
            }
            update_map_cell_flags_with_item_limit(sound_x, sound_y, sound_mode);
        }

        if (extra_cleanup != 0) {
            detach_record_and_update_slot_state(object);
        }
        unlink_entity_node(object);
        NODE_MARK_REMOVE(object);
    }

    clear_item_slot(handle);
    return index;
}

/* Preserve the sound sequence for tutorial mode or within a normal floor group. */
s32 set_music_hold_for_floor_change(void) {
    GameState *state = GAME_STATE;
    s32 mode;
    s32 boundaryValue;

    mode = state->dungeon_mode_state;
    scene_music_hold = 0;
    if (mode == 1 || (mode == 0 &&
        (boundaryValue = state->dungeon_floor,
         boundaryValue / 5 == (boundaryValue + 1) / 5))) {
        scene_music_hold = 1;
        return 1;
    }
    return 0;
}
#include "modules/dungeon_engine_dungeon_util_fragment_c1094.h"


/* When unblocked, clears a set flag and decrements its counter before running updates. */
void restore_actor_script_when_unblocked(void) {
    if (!(dungeon_floor_flags & FLOOR_MENU_BLOCKED) && !(system_update_flags & LOG_SCRIPTED_SCENE)) {
        if (dungeon_event_pending_flag != 0) {
            dungeon_event_pending_flag = 0;
            g_dungeon_status.activity_counts.parts.pending_action_count--;
        }
        call_script(restore_actor_script);
        clear_script_pending_values();
    }
}


/* Combine the adjusted input divided by four with the helper result low bits. */
s32 get_random_scaled_value(s16 input_value) {
    s16 adjusted_value;

    adjusted_value = input_value;
    if (input_value == 0xFF) {
        adjusted_value = 0x1E;
    }
    return (adjusted_value >> 2) + (generate_random_value() & 3);
}

/* Save and clear bit 4 of the current record flags. */
void save_and_clear_actor_blind_flag(void) {
    saved_actor_blind_flag = (dungeon_player_actor->creature.state_flags >> 4) & 1;
    dungeon_player_actor->creature.state_flags &= ~ACTOR_BLIND;
}

/* Restore bit 4 of the current record flags when it was saved as set. */
void restore_actor_blind_flag(void) {
    if (saved_actor_blind_flag != 0) {
        dungeon_player_actor->creature.state_flags |= ACTOR_BLIND;
    }
}

/* Counts the carried items of this kind and id. */
s16 count_carried_items(s32 item_kind, s32 item_id) {
    s32 match_count;
    s32 entry_index;
    s32 packed_value;

    packed_value = (item_kind << 8) | (item_id & 0xFF);
    match_count = 0;
    entry_index = 0x13;
    packed_value &= 0xFFFF;
    do {
        /* BUG: the scan covers all 20 entries, and empty item_list slots hold null, so retail reads the halfword
         * at address 0 for each. Harmless on the console: the low 64 KB is mapped kernel RAM, so the load does not
         * fault. */
        if (*(u16 *)GAME_STATE->item_list[entry_index] == packed_value) {
            match_count++;
        }
        entry_index--;
    } while (entry_index >= 0);
    return match_count;
}


/* Whether the player has the item: 1 if it is among the 64 stored at home, else the number of carried ones. */
s16 player_has_item(s32 item_kind, s32 item_id) {
    s32 packedBytes = item_kind << 8;
    s32 remainingEntries;
    s32 searchKey;
    u16 *entry;

    packedBytes |= item_id & 0xFF;
    remainingEntries = 0x3F;
    searchKey = packedBytes & 0xFFFF;
    entry = (u16 *)&GAME_STATE->storage_items[63];

    while (1) {
        if (*entry == searchKey)
            return 1;
        if (--remainingEntries < 0)
            break;
        entry -= 2;
    }
    return count_carried_items(item_kind & 0xFF, item_id & 0xFF);
}

#include "dungeon/system/random_range.h"

/* Stocks a floor with monsters: tries one spawn for each of the 16 entries of the spawn table, then four to eight
 * from random entries. */
void spawn_initial_floor_monsters(void) {
    s32 repeat_count;
    s32 call_index;
    s32 scaled_value;

    repeat_count = random_dungeon_range_16(4, 8);
    for (call_index = 0; call_index < 0x10; call_index++) {
        scaled_value = (call_index + 2) << 0x10;
        spawn_floor_monster_from_table(scaled_value >> 0x10);
    }
    call_index = 0;
    if (call_index < repeat_count) {
        do {
            spawn_floor_monster_from_table(1);
            call_index += 1;
        } while (call_index < repeat_count);
    }
}

/* Clears the item mark of the egg with subtype 1. */
void clear_fixed_item_mark_flag(void) {
    s8 command[2];

    command[0] = 1;
    command[1] = 0x12;
    unmark_selected_item(&command[0]);
}

#include "dungeon/item/category.h"

/* Restores item flag 0x400 across the item category table from the RAM bitmap, then calls clear_fixed_item_mark_flag. */
void restore_marked_item_flags(void)
{
    ItemCategory *group;
    s32 group_index;
    s32 item_index;
    s32 clear_mask;

    group_index = 0;
    clear_mask = ~ITEM_NAME_UNKNOWN;
    for (; group_index < 0x13; group_index++) {
        group = &item_category_groups[group_index];
        for (item_index = 0; item_index < group->count; item_index++) {
            group->records.full[item_index].flags &= clear_mask;
            if ((GAME_STATE->item_mark_bits[0][group_index * 8 + item_index / 8] >> (item_index & 7)) & 1) {
                group->records.full[item_index].flags |= ITEM_NAME_UNKNOWN;
            }
        }
    }
    clear_fixed_item_mark_flag();
}


/* Advances the phase and sets all three color channels to the same intensity. */
void update_sine_pulse_color(SinePulseBody *phase_state, s32 unused, SpriteFrameState *sprite) {
    s32 phase;
    s8 intensity;

    phase = ++phase_state->phase;
    intensity = (rsin(phase << 6) >> 7) + 0x60;
    sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = intensity;
}

/* Adds 0, step, 2 * step and so on to the X offsets of a sprite's parts, up to and including the last part, marked by
 * negative flags. */
void stagger_sprite_x_offsets_by_step(SpritePartTexture *command, s16 step)
{
    s32 index;

    index = 0;
    for (;;) {
        command->offset_x += index * step;
        if (command->flags < 0) {
            return;
        }
        index++;
        command++;
    }
}



/* Allocate an object and initialize its sprite, position, scale, and render state. */
void *create_pulsing_effect_object(void) {
    SpriteFrameState *sprite_state;
    SpritePartTexture *glyphs;
    SinePulseBody *label;
    SinePulseNode *node;
    ObjectPosition *position;
    CommandSlot *glyph_start;

    node = (SinePulseNode *)allocate_flagged_object_node(NODE_WITH_SPRITE);
    if (node != NULL) {
        position = node->header.position;
        sprite_state = node->header.sprite;
        label = &node->body;
        position->x.w.i = 0x3C;
        position->y.w.i = 0x40;
        label->draw_flags = 1;
        sprite_state->scale_x = sprite_state->scale_y = ONE * 3 / 2;
        node->header.update_callback = update_sine_pulse_color;
        register_node(&node->header, transform_linked_quad_batches);
        glyphs = label->glyphs;
        label->commands = label->command_list;
        label->colors = &label->glyph_color;
        glyph_start = decode_fullwidth_text(glyphs, pulsing_effect_text, 0);
        node->body.command_list[0] = (CommandSlot *)((unsigned long)glyph_start & 0x7FFFFFFF);
        offset_record_coordinates(glyphs, 0xA8, (s16)((0 - glyphs->offset_y) + 8));
        stagger_sprite_x_offsets_by_step(glyphs, 4);
        set_record_flags_and_negate_x(glyphs, 8);
        or_record_list_halfword_flags(glyphs, 0x20);
        or_flags_into_record_list(glyphs, 2);
        node->body.glyph_color = COLOR_NEUTRAL;
        node->body.command_list[1] = 0;
    }
    return node;
}

/* Advances the random seed and returns a 15-bit random value. */
s32 generate_random_value(void) {
    u32 next_seed;

    next_seed = (g_game_work.randSeed * 0x41C64E6D) + 0x3039;
    g_game_work.randSeed = next_seed;
    return (next_seed >> 0x10) & 0x7FFF;
}

/* Saves or restores the random seed according to the low 16 bits of save_seed. */
void save_or_restore_random_seed(s32 save_seed) {
    GameWork *rng_state = &g_game_work;
    s32 save_flag = save_seed << 16;

    if (save_flag != 0) {
        saved_random_seed[0] = rng_state->randSeed;
        return;
    }
    rng_state->randSeed = saved_random_seed[0];
}

/* Set the dungeon random seed, g_game_work.randSeed, to a saved value. */
void restore_dungeon_random_seed(s32 saved_seed) {
    g_game_work.randSeed = saved_seed;
}


/* Return a 16-bit random value within the inclusive bounds. */
u16 random_dungeon_range_16(u32 bound_a, u32 bound_b) {
    u32 random_value;
    u32 upper;
    u32 lower;

    lower = bound_a;
    upper = bound_b;
    if (upper < lower) {
        random_value = upper;
        upper = lower;
        lower = random_value;
    }
    random_value = generate_random_value() & 0xFFFF;
    return random_value % (upper - lower + 1) + lower;
}


/* Counts active entries whose first two key bytes match the given values. */
s16 count_floor_items_at_tile(s16 first_key, s16 second_key) {
    DungeonItemEntry *status_entry;
    DungeonItemPosition *key_entry;
    s16 match_count;
    s32 entry_index;
    s32 match_first;
    s32 match_second;
    s8 zero;

    zero = 0;
    match_count = zero;
    entry_index = zero;
    match_first = first_key;
    match_second = second_key;
    key_entry = dungeon_ground_item_positions;
    status_entry = dungeon_ground_items;
    do {
        if ((status_entry->kind != 0) && (key_entry->x == match_first)
            && (key_entry->y == match_second)) {
            match_count += 1;
        }
        key_entry++;
        entry_index += 1;
        status_entry += 1;
    } while (entry_index < GROUND_ITEM_COUNT);
    return match_count;
}
