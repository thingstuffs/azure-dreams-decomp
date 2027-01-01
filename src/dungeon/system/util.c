#include "dungeon/player.h"
#include "dungeon/system.h"
#include "dungeon/data.h"
#include "common.h"
#include "engine/scene/transition_audio_and_timing.h"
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
#include "shared/item_ids.h"
#include "shared/monster_ids.h"

enum StatusLabelIndex {
    /* Use label zero when the status scan finds no match after the monster MP and awareness checks */
    STATUS_LABEL_DEFAULT = 0,
    /* After the monster checks, test status 14 first and fall back to HP below one if its slot is absent */
    STATUS_LABEL_LAST_INDEX = 14,
};
#define ITEM_KEY_SUBTYPE_MASK 0xFF
#define ITEM_KEY_MASK 0xFFFF
#define FLOOR_SPAWN_TABLE_COUNT 0x10
#define GAME_RAND_RESULT_MASK 0x7FFF

/* temporary_actor_count limits simultaneous temporary actors. */
#define TEMPORARY_ACTOR_LIMIT 0x20 /* Refuse another temporary actor once the counter reaches the limit */

/* Increment the counter up to 32 and report whether it advanced. */
s16 increment_bounded_counter(void) {
    if (temporary_actor_count < TEMPORARY_ACTOR_LIMIT) {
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
#include "shared/spell_ids.h"
#include "engine/text.h"

/* Send the low 16 bits of the value to SD_Call as a sound command and return its result; while a log is restored do
 * nothing and return 0. */
s32 play_sound_if_enabled(s32 sound_command) {
    s32 result;

    if (GAME_STATE->log.head.flags & LOG_RESTORE) {
        result = 0;
    } else {
        result = SD_Call(sound_command & 0xFFFF);
    }
    return result;
}

/* A Shift JIS lowercase trail byte differs from its uppercase counterpart by a fixed amount. */
/* Subtract the gap between lowercase and uppercase trail bytes to capitalize a letter */
#define FULLWIDTH_CASE_DELTA 0x21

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
        if ((u8)cursor[0] == FULLWIDTH_ALNUM_LEAD) {
            trail_byte = cursor[1];
            if ((u32)((trail_byte + 0x7F) & 0xFF) < 0x1AU) {
                cursor[1] = trail_byte - FULLWIDTH_CASE_DELTA;
            }
        }
        return queue_pool_service_script(text);
    }
    return 0;
}

/* Return the index of the first nonempty ability slot in the requested group, or -1. */
s16 find_ability_slot_by_group(ActorRecord *actor, s16 ability_id) {
    s32 index;

    for (index = 0; index < ACTOR_ABILITY_COUNT; index++) {
        u8 slot_ability_id = actor->creature.abilities[index].id;

        if (slot_ability_id != SPELL_NONE && (ability_id - 1) / 3 == (slot_ability_id - 1) / 3) {
            return index;
        }
    }
    return ABILITY_SLOT_NOT_FOUND;
}
#include "shared/game_work.h"
#include "shared/object_flags.h"

/* Fades and pulses the effect and flashes the target's sprite; when the fade ends, puts that sprite back to
 * neutral color and removes the effect. */
void update_pulsing_effect_brightness(PulsingEffectWork *effect, ObjectPosition *unused_position,
                                      SpriteFrameState *sprite) {
    s32 fade_step;
    s32 brightness;
    s32 pulse_scale;
    u16 tilt;
    SpriteFrameState *target_sprite;
    GameWork *global_state = &g_game_work;

    if (effect->phase == ELLIPSE_PULSE_BRIGHTEN) {
        if (global_state->frame_counter & 1) {
            brightness = effect->brightness >> 1;
        } else {
            effect->brightness += (192 - effect->brightness) / effect->timer;
            brightness = (u8)effect->brightness;
        }
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = brightness;

        effect->timer--;
        if (effect->timer <= 0) {
            effect->timer = 16;
            effect->phase++;
        }
    } else {
        if (global_state->frame_counter & 1) {
            sprite->color.word = 0;
        } else {
            fade_step = effect->brightness / effect->timer;
            effect->brightness -= fade_step;
            brightness = (u8)effect->brightness;
            sprite->color.c.r = sprite->color.c.g = sprite->color.c.b =
                brightness;
        }

        effect->timer--;
        if (effect->timer <= 0) {
            target_sprite = NODE_HEADER(effect->target)->sprite;
            target_sprite->color.c.r = COLOR_NEUTRAL_LEVEL;
            target_sprite->color.c.g = COLOR_NEUTRAL_LEVEL;
            target_sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
            NODE_MARK_REMOVE(effect);
            return;
        }
    }

    effect->tick++;
    pulse_scale = (rsin(effect->tick << 9) >> 4) + ONE;
    sprite->scale_x = pulse_scale;
    sprite->scale_y = pulse_scale;

    tilt = -0x40;
    if (effect->tick & 1) {
        tilt = 0x40;
    }
    sprite->angle_z = tilt;

    brightness = ((effect->tick & 3) << 4) + 64;
    target_sprite = NODE_HEADER(effect->target)->sprite;
    target_sprite->color.c.r = brightness;
    target_sprite->color.c.g = brightness;
    target_sprite->color.c.b = brightness;
}
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"

#include "engine/node/registration.h"
#include "dungeon/effect/screen.h"

/* Creates a pulsing ellipse sprite for the given actor on the given position and plays its sound. Returns the node,
 * or 0 if none. */
void *create_textured_ellipse_effect(ObjectPosition *position, ActorRecord *target) {
    GpuRectBuffer texture_rect;
    ObjectNodeHeader *object;
    SpriteFrameState *render_data;
    PulsingEffectWork *effect;

    object = alloc_list_node(NODE_WITH_SPRITE | NODE_EVICTABLE, &scene_object_list_anchor.next);
    if (object != NULL) {
        object->update_callback = &update_pulsing_effect_brightness;
        register_node(object, project_sprite_chain);
        render_data = object->sprite;
        object->position = position;
        render_data->source = &pulsing_effect_ellipse_commands;
        render_data->scale_x = render_data->scale_y = ONE;
        effect = NODE_BODY(object);
        effect->target = target;
        effect->timer = 4;
        texture_rect.words[0] = RECT_WORD(832, 384);
        texture_rect.words[1] = RECT_WORD(64, 64);
        draw_textured_ellipse(&pulsing_effect_ellipse_parameters, &texture_rect, ELLIPSE_CLEAR_RECT, ELLIPSE_OPAQUE);
        play_sound_if_enabled(AUDIO_DAMAGE_RETURN);
    }
    return object;
}

/* Values of FloorLabelTransitionBody.phase. */
enum FloorLabelPhase {
    FLOOR_LABEL_SLIDE_IN = 0, /* Slide in from the right and shrink from double width to normal over 24 ticks */
    FLOOR_LABEL_HOLD = 1, /* Keep the label in place for 48 ticks or until a button press, then start the fade */
    FLOOR_LABEL_FADE = 2, /* Fade all three color channels to black over 32 ticks and remove the label */
};

/* Interpolate effect values, hold briefly, then fade the colors and mark completion. */
void update_effect_position_and_scale_transition(FloorLabelTransitionBody *transition, ObjectPosition *position,
                                                 SpriteFrameState *sprite) {
    s16 divisor;
    s16 state;
    u16 scale_x;

    state = transition->phase;
    if (state == FLOOR_LABEL_SLIDE_IN) {
        position->x.w.i += (transition->target_x - position->x.w.i) / transition->ticks_left;

        scale_x = sprite->scale_x;
        divisor = transition->ticks_left;
        sprite->scale_x =
            scale_x + ((ONE - scale_x) / divisor);

        transition->ticks_left--;
        if (transition->ticks_left <= 0) {
            transition->ticks_left = 48;
            sprite->scale_x = ONE;
            transition->phase++;
        }
    } else if (state == FLOOR_LABEL_HOLD) {
        if (g_game_work.controller.pressed != 0) {
            transition->ticks_left = 0;
        }

        transition->ticks_left--;
        if (transition->ticks_left <= 0) {
            transition->ticks_left = 32;
            transition->phase++;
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

/* Always allow fast turns on restore. Otherwise block them during scripts or playback, when menus are blocked, or
 * when an enemy within four tiles on both axes has neither the asleep nor the MP-empty flag. */
s32 check_fast_turn_allowed(void) {
    u16 log_flags;
    SpriteFrameState *origin_coords;
    PlayerRecord **entry_addr;
    ActorRecord *entry;
    ActorRecord *first_entry;
    SpriteFrameState *entry_coords;

    entry_addr = &dungeon_player_actor;
    log_flags = GAME_STATE->log.head.flags;
    entry = &(*entry_addr)->actor;
    if (log_flags & LOG_RESTORE) {
        return 1;
    }
    if (log_flags & (LOG_SCRIPTED_SCENE | LOG_PLAYBACK)) {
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

/* Copy the 16-bit floor turn count into the game state's 32-bit saved counter. */
void store_dungeon_turn_counter(void) {
    GAME_STATE->saved_turn_counter = g_dungeon_status.turn_counter;
}

/* Counts 16 ticks, then ends one pending action and removes the node. */
void finish_pending_action_after_delay(TimedStatusObjectBody *counter) {
    counter->tick_count++;
    if (counter->tick_count >= 16) {
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        NODE_MARK_REMOVE(counter);
    }
}

/* Creates a timer object and counts it as a pending action; finish_pending_action_after_delay ends both. */
void create_pending_action_delay(void) {

    alloc_flagged_object_node(0)->update_callback = &finish_pending_action_after_delay;
    g_dungeon_status.activity_counts.parts.pending_action_count += 1;
}
#include "shared/entity.h"

/* Applies damage capped to leave one HP and displays the hit effect when applicable. */
void apply_poison_damage(ActorRecord *entity, ObjectPosition *effect_pos) {
    s32 current_hp;
    s32 poison_damage_base;
    s32 damage;
    u8 max_hp;

    if ((entity->creature.state_flags & ACTOR_POISONED) && ((entity->creature.hp + entity->creature.hp_delta) >= 2)) {
        max_hp = entity->creature.max_hp;
        poison_damage_base = max_hp + 0xF;
        entity->creature.movement_facing = entity->creature.facing + ANGLE_HALF_TURN;
        if (poison_damage_base < 0) {
            poison_damage_base = max_hp + 0x1E;
        }
        damage = poison_damage_base >> 4;
        current_hp = entity->creature.hp + entity->creature.hp_delta;
        if ((current_hp - damage) <= 0) {
            damage = current_hp - 1;
        }
        if (damage != 0) {
            entity->creature.state_flags &= ~ACTOR_HURT_BY_EFFECT;
            if (!(NODE_HEADER(entity)->sprite->flags & SPRITE_OFFSCREEN)) {
                create_actor_value_popup(POPUP_NUMBER | POPUP_PALETTE_DAMAGE, entity, damage, POPUP_FADE_OUT);
                entity->creature.hp_delta -= damage;
                spawn_randomized_particle_burst(effect_pos->x.w.i, effect_pos->y.w.i, effect_pos->z.w.i - 8,
                                                POISON_PARTICLE_RGB, BLEND_ADD, BURST_SOUND_ON);
                return;
            }
            entity->creature.hp -= damage;
        }
    }
}

#include "shared/dungeon_item_entries.h"
#include "town/player/overlay_height_data.h"

/* Puts the item on the floor at or near the actor's tile, or loses it when there is no room, clears its item slot and
 * ends one pending action. */
void place_actor_item(ActorRecord *actor, struct DungeonItemEntry *item) {
    ObjectPosition *position;

    position = NODE_HEADER(actor)->position;
    place_item_at_valid_floor_position((u16)position->x.w.i >> TILE_SHIFT,
                                       (u16)position->y.w.i >> TILE_SHIFT,
                                       position->z.w.i,
                                       get_item_icon(item->kind, item->subtype), item);
    play_sound_if_enabled(AUDIO_PUT_DOWN);
    clear_item_slot(item);
    g_dungeon_status.activity_counts.parts.pending_action_count--;
}

/* Advance a rectangle's right edge toward 320 and queue it for rendering. */
s32 draw_expanding_screen_rectangle(ExpandingScreenRectangleBody *body, ObjectPosition *unused_position,
                                    SpriteFrameState *unused_sprite) {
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
    SetDrawMode(draw_mode, 0, GPU_DITHER_OFF, body->tpage, NULL);
    /* The color and command share a word. SetPolyF4 sets the command byte below. */
    quad->color.word = body->color;
    SetPolyF4((POLY_F4 *)quad);
    SetSemiTrans(quad, GPU_SEMITRANS_ON);
    /* The two left corners are stored as whole words. */
    quad->xy2.word = 0xE00000;
    quad->xy0.word = 0;
    quad->xy1.parts.y = 0;
    quad->xy3.parts.y = OVERLAY_BUFFER_HEIGHT;
    frames_left = --body->frames_left;
    if (frames_left > 0) {
        s32 x_delta = 320 - body->right_x;
        body->right_x += x_delta / frames_left;
    } else {
        body->frames_left = 0;
        body->right_x = 320;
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
        settings->color = COLOR_WHITE;
        settings->tpage = BLEND_SUBTRACT;
        settings->order_index = 1;
    }
}

/* Create the expanding screen rectangle, drawn by draw_expanding_screen_rectangle, with six frames to run. Return it,
 * or 0 if no node. */
ObjectNodeHeader *create_expanding_screen_rectangle(void) {
    ObjectNodeHeader *object;
    ExpandingScreenRectangleBody *rectangle;

    object = alloc_flagged_object_node(0);
    if (object != NULL) {
        register_node(object, &draw_expanding_screen_rectangle);
        rectangle = NODE_BODY(object);
        rectangle->frames_left = 6;
        rectangle->order_index = 0x10;
    }
    return object;
}

/* Raises the full-screen gray intensity to 255 and marks the scene covered when time runs out. Whenever the map
 * backdrop is absent, clears that mark and requests removal of the ramp. */
void update_timed_intensity_ramp(GrayscaleRampBody *ramp) {
    s16 ticks_left;

    ticks_left = --ramp->ticks_left;
    if (ticks_left > 0) {
        ramp->intensity += (COLOR_CHANNEL_MAX - ramp->intensity) / ticks_left;
    } else {
        ramp->intensity = COLOR_CHANNEL_MAX;
        ramp->ticks_left = 0;
        dungeon_floor_flags |= FLOOR_SCENE_COVERED;
    }
    if (!(dungeon_floor_flags & FLOOR_MAP_BACKDROP)) {
        dungeon_floor_flags &= ~FLOOR_SCENE_COVERED;
        NODE_SET_REMOVE(ramp);
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}
#include "shared/gpu_packets.h"

/* Queue the full-screen grayscale quad and its draw mode at ordering table slot 16 plus the supplied index. */
s32 draw_fullscreen_grayscale_quad(GrayscaleRampBody *ramp, ObjectPosition *unused_position,
                                   SpriteFrameState *unused_sprite) {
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

    SetDrawMode(draw_mode, 0, GPU_DITHER_OFF, BLEND_SUBTRACT, NULL);

    color = ramp->intensity;
    quad->color.word = color | (color << 8) | (color << 16);
    SetPolyF4((POLY_F4 *)quad);
    SetSemiTrans(quad, GPU_SEMITRANS_ON);

    quad->xy1.word = 0x140;
    quad->xy0.word = 0;
    quad->xy2.word = 0xE00000;
    quad->xy3.word = 0xE00140;

    AddPrim(&g_game_work.draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE + ramp->order_index], quad);
    AddPrim(&g_game_work.draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE + ramp->order_index], draw_mode);
    return 0;
}

/* Create an eight-tick full-screen grayscale ramp drawn at ordering table slot 16 plus the argument. Return the
 * node or null. */
void *create_fullscreen_grayscale_ramp(s16 order_index) {
    ObjectNodeHeader *object;
    GrayscaleRampBody *ramp;

    object = alloc_flagged_object_node(0);
    if (object != NULL) {
        object->update_callback = &update_timed_intensity_ramp;
        register_node(object, &draw_fullscreen_grayscale_quad);
        ramp = NODE_BODY(object);
        ramp->ticks_left = 8;
        ramp->order_index = order_index;
    }
    return object;
}

/* Tells that the item was fed to the actor (message_kind 0x15) or hit it. */
void show_item_feeding_or_hit_message(struct ActorRecord *entity, struct DungeonItemEntry *item, s32 message_kind) {
    void *message;

    message = get_unused_text_buffer();
    if ((s16)message_kind == ITEM_ACTION_ON_FAMILIAR) {
        clear_byte_and_advance(append_sixteen_frame_wait(expand_text_control_codes(
            fullwidth_period, append_entity_display_text(
                                  entity, expand_text_control_codes(dungeon_item_fed_first_infix_message,
                                                                    append_item_name_with_value(item, message))))));
    } else {
        clear_byte_and_advance(append_sixteen_frame_wait(expand_text_control_codes(
            fullwidth_period, append_entity_display_text(
                                  entity, expand_text_control_codes(dungeon_item_hits_infix_message,
                                                                    append_item_name_with_value(item, message))))));
    }
    display_text_with_fullwidth_adjustment(message);
}

#include "dungeon/item/message.h"

void display_actor_item_status_message(struct ActorRecord *actor, struct DungeonItemEntry *item) {
    void *message_start;
    u8 *text_cursor;
    u8 *text_end;

    text_end = append_item_name_with_value(item, text_cursor = get_unused_text_buffer());
    message_start = text_cursor;
    text_cursor = text_end;
    clear_byte_and_advance(append_sixteen_frame_wait(expand_text_control_codes(
        fullwidth_period, append_entity_display_text(
                              actor, expand_text_control_codes(dungeon_item_fed_second_infix_message, text_cursor)))));
    display_text_with_fullwidth_adjustment(message_start);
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
    s32 speed_status;
    char *selected_value;

    if (actor->creature.species != MONSTER_PLAYER) {
        if (actor->creature.mp == 0) {
            selected_value = empty_mp_actor_status_label;
            return selected_value;
        }
        if (!(actor->creature.state_flags & ACTOR_PLAYER_AWARE)) {
            selected_value = unaware_actor_status_label;
            return selected_value;
        }
    }
    state_index = STATUS_LABEL_LAST_INDEX;
    speed_status = STATUS_SPEED;
    for (; state_index >= 0; state_index--) {
        state_result = get_entity_effect_value(&actor->creature, (s8)state_index);
        if (state_result > 0) {
            if (state_index == speed_status) {
                selected_value = positive_status_7_label;
                return selected_value;
            }
        }
        if (state_result != 0) {
            selected_value = actor_status_label_table[state_index];
            return selected_value;
        }
    }
    selected_value = actor_status_label_table[STATUS_LABEL_DEFAULT];

    return selected_value;
}

#include "dungeon/level/unlink_entity_node_api.h"
#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"
#include "dungeon/player/familiar_record.h"

/* Gives up an item's familiar: updates its town record, takes it off the floor if out and clears the item. Returns
 * its town or familiar slot. */
s32 release_familiar_and_clear_item(DungeonItemEntry *familiar_item, s32 extra_cleanup) {
    s32 tile_mask;
    s32 index;
    void **object_slot;
    void **object_table;
    ActorRecord *familiar;
    SpriteFrameState *sprite;
    u8 tile_x;
    u8 tile_y;

    object_table = familiar_record_slots;
    index = familiar_item->flags & FAMILIAR_RECORD_MASK;
    object_slot = &object_table[index];
    familiar = *object_slot;
    *object_slot = NULL;
    index = familiar->creature.town_monster_slot;

    if (index < TOWN_MONSTER_COUNT) {
        familiar->creature.taken_from_hut = 0;
        build_entity_slot_snapshot(&GAME_STATE->town_monsters[index], familiar);
    }

    if (familiar_item->flags & ITEM_IN_USE) {
        index = find_player_familiar_slot(familiar);
        if (index >= 0) {
            dungeon_player_actor->actor.tail.player.familiars[index] = NULL;
            dungeon_player_actor->familiar_items[index] = NULL;
        }

        if (get_entity_effect_value(&familiar->creature, STATUS_NO_TILE_OCCUPANCY) == 0) {
            sprite = NODE_HEADER(familiar)->sprite;
            tile_x = sprite->tile_x;
            tile_y = sprite->tile_y;
            tile_mask = TILE_OTHER_SIDE_COUNT_MASK;
            if (familiar->creature.state_flags & ACTOR_PLAYER_SIDE) {
                tile_mask = TILE_PLAYER_SIDE_COUNT_MASK;
            }
            update_map_cell_flags_with_item_limit(tile_x, tile_y, tile_mask);
        }

        if (extra_cleanup != RELEASE_SLOT_SKIP_DETACH) {
            detach_record_and_update_slot_state(familiar);
        }
        unlink_entity_node(familiar);
        NODE_MARK_REMOVE(familiar);
    }

    clear_item_slot(familiar_item);
    return index;
}

/* Sets the music hold for the floor change on the first visit, or when the next story floor is in the same group
 * of five. Returns 1 if set, else 0. */
s32 set_music_hold_for_floor_change(void) {
    GameState *state = GAME_STATE;
    s32 mode;
    s32 dungeon_floor;

    mode = state->dungeon_mode_state;
    scene_music_hold = SCENE_MUSIC_FREE;
    if (mode == DUNGEON_MODE_FIRST_VISIT || (mode == DUNGEON_MODE_STORY &&
                                             (dungeon_floor = state->dungeon_floor,
                                              dungeon_floor / 5 == (dungeon_floor + 1) / 5))) {
        scene_music_hold = SCENE_MUSIC_HOLD;
        return 1;
    }
    return 0;
}
#include "modules/dungeon_engine_dungeon_util_fragment_c1094.h"

/* Outside scripted scenes, if menus are unblocked, clear any pending dungeon event and subtract it from the action
 * count. Run the actor restoration script and clear pending script values. */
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

/* Treat 255 as 30, shift the input right two bits and add a random value from 0 to 3. */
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
    saved_actor_blind_flag = (dungeon_player_actor->actor.creature.state_flags >> 4) & 1;
    dungeon_player_actor->actor.creature.state_flags &= ~ACTOR_BLIND;
}

/* Restore bit 4 of the current record flags when it was saved as set. */
void restore_actor_blind_flag(void) {
    if (saved_actor_blind_flag != 0) {
        dungeon_player_actor->actor.creature.state_flags |= ACTOR_BLIND;
    }
}

/* Counts the carried items of this kind and id. */
s16 count_carried_items(s32 item_kind, s32 item_id) {
    s32 match_count;
    s32 entry_index;
    s32 packed_value;

    packed_value = (item_kind << ITEM_KIND_SHIFT) | (item_id & ITEM_KEY_SUBTYPE_MASK);
    match_count = 0;
    entry_index = CARRIED_ITEM_LAST_INDEX;
    packed_value &= ITEM_KEY_MASK;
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
    s32 packedBytes = item_kind << ITEM_KIND_SHIFT;
    s32 remainingEntries;
    s32 searchKey;
    DungeonItemEntry *entry;

    packedBytes |= item_id & ITEM_KEY_SUBTYPE_MASK;
    remainingEntries = 63;
    searchKey = packedBytes & ITEM_KEY_MASK;
    entry = &GAME_STATE->storage_items[63];

    while (1) {
        if (*(u16 *)entry == searchKey) /* kind and subtype as one halfword */
            return 1;
        if (--remainingEntries < 0)
            break;
        entry--;
    }
    return count_carried_items(item_kind & 0xFF, item_id & 0xFF);
}

#include "dungeon/system/random_range.h"

/* Goes through the 16 entries of the spawn table, making each entry's monster and removing it at once, then tries
 * to place four to eight monsters from random entries. */
void spawn_initial_floor_monsters(void) {
    s32 repeat_count;
    s32 call_index;
    s32 shifted_mode;

    repeat_count = random_dungeon_range_16(4, 8);
    for (call_index = 0; call_index < FLOOR_SPAWN_TABLE_COUNT; call_index++) {
        shifted_mode = (call_index + FLOOR_SPAWN_FIXED_BASE) << 16;
        spawn_floor_monster_from_table(shifted_mode >> 16);
    }
    call_index = 0;
    if (call_index < repeat_count) {
        do {
            spawn_floor_monster_from_table(FLOOR_SPAWN_INITIAL);
            call_index += 1;
        } while (call_index < repeat_count);
    }
}

/* Clears the item mark of the egg with subtype 1. */
void clear_fixed_item_mark_flag(void) {
    s8 item_key[2];

    item_key[0] = MONSTER_HIKEWNE;
    item_key[1] = ITEM_KIND_EGG;
    unmark_selected_item(&item_key[0]);
}

#include "dungeon/item/category.h"
#include "engine/text.h"

/* Restores item flag 0x400 across the item category table from the RAM bitmap, then calls clear_fixed_item_mark_flag. */
void restore_marked_item_flags(void) {
    ItemCategory *group;
    s32 group_index;
    s32 item_index;
    s32 clear_mask;

    group_index = 0;
    clear_mask = ~ITEM_NAME_UNKNOWN;
    for (; group_index < ITEM_MARK_GROUP_COUNT; group_index++) {
        group = &item_category_groups[group_index];
        for (item_index = 0; item_index < group->count; item_index++) {
            group->records.full[item_index].flags &= clear_mask;
            if ((GAME_STATE->item_mark_bits[group_index * 8 + item_index / 8] >> (item_index & 7)) & 1) {
                group->records.full[item_index].flags |= ITEM_NAME_UNKNOWN;
            }
        }
    }
    clear_fixed_item_mark_flag();
}

/* Advances the phase and sets all three color channels to the same intensity. */
void update_sine_pulse_color(SinePulseBody *phase_state, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    s32 phase;
    s8 intensity;

    phase = ++phase_state->phase;
    intensity = (rsin(phase << 6) >> 7) + 0x60;
    sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = intensity;
}

/* Adds 0, step, 2 * step and so on to the X offsets of a sprite's parts, up to and including the last part, marked by
 * negative flags. */
void stagger_sprite_x_offsets_by_step(SpritePartTexture *command, s16 step) {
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

/* Create a pulsing, additive text sprite at (60, 64) with 1.5x scale and staggered glyphs. */
void *create_pulsing_effect_object(void) {
    SpriteFrameState *sprite_state;
    SpritePartTexture *glyphs;
    SinePulseBody *label;
    SinePulseNode *node;
    ObjectPosition *position;
    CommandSlot *glyph_start;

    node = (SinePulseNode *)alloc_flagged_object_node(NODE_WITH_SPRITE);
    if (node != NULL) {
        position = node->header.position;
        sprite_state = node->header.sprite;
        label = &node->body;
        position->x.w.i = 60;
        position->y.w.i = 64;
        label->batch.projection_mode = 1;
        sprite_state->scale_x = sprite_state->scale_y = ONE * 3 / 2;
        node->header.update_callback = update_sine_pulse_color;
        register_node(&node->header, transform_linked_quad_batches);
        glyphs = label->glyphs;
        label->batch.commands = label->command_list;
        label->batch.tints = &label->glyph_color;
        glyph_start = decode_fullwidth_text(glyphs, pulsing_effect_text, GLYPH_BASE_STYLE);
        node->body.command_list[0] = COMMAND_SLOT_WITH_NOTICE(glyph_start);
        offset_record_coordinates(glyphs, 168, (s16)((0 - glyphs->offset_y) + 8));
        stagger_sprite_x_offsets_by_step(glyphs, 4);
        set_record_flags_and_negate_x(glyphs, DISPLAY_FACING_TEST);
        or_record_list_halfword_flags(glyphs, BLEND_ADD);
        or_flags_into_record_list(glyphs, GPU_CODE_SEMI_TRANS);
        node->body.glyph_color.word = COLOR_NEUTRAL;
        node->body.command_list[1] = NULL;
    }
    return node;
}

/* Advances the random seed and returns a 15-bit random value. */
s32 generate_random_value(void) {
    u32 next_seed;

    next_seed = (g_game_work.randSeed * 0x41C64E6D) + 0x3039;
    g_game_work.randSeed = next_seed;
    return (next_seed >> 16) & GAME_RAND_RESULT_MASK;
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
    u32 swap_or_roll;
    u32 upper;
    u32 lower;

    lower = bound_a;
    upper = bound_b;
    if (upper < lower) {
        swap_or_roll = upper;
        upper = lower;
        lower = swap_or_roll;
    }
    swap_or_roll = generate_random_value() & 0xFFFF;
    return swap_or_roll % (upper - lower + 1) + lower;
}

/* Count occupied floor item slots at these tile coordinates regardless of height. */
s16 count_floor_items_at_tile(s16 tile_x, s16 tile_y) {
    DungeonItemEntry *ground_item;
    DungeonItemPosition *item_position;
    s16 match_count;
    s32 entry_index;
    s32 match_x;
    s32 match_y;
    s8 zero;

    zero = 0;
    match_count = zero;
    entry_index = zero;
    match_x = tile_x;
    match_y = tile_y;
    item_position = dungeon_ground_item_positions;
    ground_item = dungeon_ground_items;
    do {
        if ((ground_item->kind != ITEM_KIND_NONE) && (item_position->x == match_x) &&
            (item_position->y == match_y)) {
            match_count += 1;
        }
        item_position++;
        entry_index += 1;
        ground_item += 1;
    } while (entry_index < GROUND_ITEM_COUNT);
    return match_count;
}
