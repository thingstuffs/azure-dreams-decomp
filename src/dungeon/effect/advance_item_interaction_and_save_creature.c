#include "dungeon/level/unlink_entity_node_api.h"
#include "shared/game_state.h"
#include "shared/dungeon_item_entries.h"
#include "engine/scene.h"
#include "shared/actor_status_flags.h"
#include "shared/dungeon_actor_callbacks.h"
#include "dungeon/effect/state.h"
#include "shared/entity_height_offsets.h"
#include "common.h"
#include "dungeon/level/experience_data.h"
#include "dungeon/entity_spawn_variant_data.h"
#include "dungeon/system/random.h"
#include "dungeon/item/monster_resource_slots_g00325.h"

#include "shared/dungeon_floor.h"
#include "shared/record_ptrs.h"
#include "shared/entity.h"
#include "shared/game_work.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "shared/dungeon_status.h"

#include "dungeon/effect.h"
#include "dungeon/menu.h"
#include "dungeon/player/item.h"
#include "dungeon/player/special_table_index_g00320.h"
#include "dungeon/player/object.h"
#include "dungeon/player/state.h"
#include "dungeon/item/message.h"
#include "dungeon/player.h"
#include "engine/entity.h"
#include "engine/util.h"
#include "sdk/libc.h"
#include "dungeon/player/input.h"



#include "engine/graphics.h"

#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"

#include "dungeon/item.h"
#include "engine/resource.h"
#include "engine/item.h"
#include "slus.h"

#include "dungeon/actor/effect.h"
#include "dungeon/system.h"
#include "dungeon/level.h"
#include "dungeon/data.h"
#include "dungeon/player/familiar_frames.h"
#include "dungeon/player/familiar_record.h"
#include "dungeon/player/action_handlers_data.h"
#include "shared/item_ids.h"
#include "dungeon/level/floor_flags.h"
#include "shared/action_log_codes.h"
#include "shared/audio_commands.h"
#include "shared/pad_state.h"



/* ActorRecord.action_phase of PLAYER_STATE_HATCH_EGG. */
enum PlayerHatchPhase {
    PLAYER_HATCH_TURN = 0, /* turn to the camera */
    PLAYER_HATCH_RAISE_EGG = 1, /* wait for the end of the frames, then show the two buttons */
    PLAYER_HATCH_WAIT_INPUT = 2, /* wait for a button: spend a turn on the egg or stop */
    PLAYER_HATCH_SPEND_TURN = 3, /* wait for the end of the frames, let the others act, go back to WAIT_INPUT */
    PLAYER_HATCH_STOP = 4, /* wait for the end of the frames, then give control back */
    PLAYER_HATCH_HOLD_UP = 5, /* hold the used-up egg up */
    PLAYER_HATCH_BURST = 6, /* wait for the end of the frames, then scatter particles */
    PLAYER_HATCH_CREATE_MONSTER = 7, /* create the monster, raise it to the level of the player and show the message */
    PLAYER_HATCH_SHOW_MONSTER = 8, /* wait for other actions, then for 32 ticks or a button */
    PLAYER_HATCH_STORE = 9, /* wait for the end of the frames, then store the monster as a familiar */
    PLAYER_HATCH_WAIT_SHRINK = 10, /* wait until the monster has shrunk, then remove its body */
    PLAYER_HATCH_FINISH = 11, /* wait for the end of the frames, then give control back */
};

/* Advances the item interaction, spawning, initializing, and saving a linked creature. */
void update_player_egg_hatching(
    PlayerRecord *action,
    ObjectPosition *position,
    SpriteFrameState *sprite,
    ActorRecord *actor)
{
    SVECTOR spawn_offset;
    s16 spawn_height;
    void *creature_variant;
    void *message_start;
    s32 wear;
    s32 event_flags;
    s32 item_word;
    s32 use_item;
    s16 use_item_test;
    void *message_end;
    s32 save_slot;
    u8 command;
    u16 sprite_flags;
    u16 final_flags;
    u32 experience;
    DungeonItemEntry *used_item;
    DungeonItemEntry *spawn_item;
    DungeonItemEntry *worn_item;
    u8 *direction_anim;
    GameWork *view_base;
    u8 species;
    ObjectPosition *creature_pos;
    DungeonGlobalStatus *summon_state;
    DungeonItemEntry *item_entry;
    ActorRecord *stored_creature;
    ActorRecord *finished_creature;
    ActorRecord *finished_actor;
    ActorRecord *saved_creature;
    ActionLogEntry *input_command;
    ObjectNodeHeader *item_effect;
    HeldItemAttachment *item_state;
    ActorRecord *summoned;
    SpriteFrameState *creature_sprite;
    ActorRecord *linked_creature;
    u32 *level_thresholds;
    u32 *level_table;
    FamiliarRecord *save_data;
    ActorRecord *hidden_creature;
    ActorRecord *release_value;
    GameWork *work = &g_game_work;
    PlayerActionHandler dispatch_callback;
    s32 cancel_test;
    PlayerActionHandler input_callback;

    switch (action->actor.action_phase) {
    case PLAYER_HATCH_TURN:
        view_base = &g_game_work;
        if (NEAREST_DIRECTION(view_base->view.camera_rotation.parts.viewAngle + actor->creature.facing) == VIEW_DIRECTION_FRONT) {
            sprite->frameTable = item_interaction_start_direction_frames;
            set_sprite_animation_frame(sprite, item_interaction_start_direction_frames[NEAREST_DIRECTION(view_base->view.camera_rotation.parts.viewAngle + actor->creature.facing)], 0, 1);
            action->actor.action_timer = 0x12;
            action->actor.action_phase++;
            return;
        }
        actor->creature.facing += ANGLE_STEP;
        return;
    case PLAYER_HATCH_RAISE_EGG:
        action->actor.action_timer--;
        if (action->actor.action_timer == 0) {
            play_sound_if_enabled(0x701);
        }
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        sprite->frameTable = item_interaction_followup_direction_frames;
        set_sprite_animation_frame(sprite, item_interaction_followup_direction_frames[VIEW_DIRECTION(actor->creature.facing)], 0, 1);
        action->actor.action_phase++;
        if (!(GAME_STATE->log.head.flags & LOG_PLAYBACK)) {
            build_hud_button_label_widget(0x22, 0xF2, 0xBA, 0x105, 0, 8);
            build_hud_button_label_widget(0x23, 0xE0, 0xCE, 0x104, 1, 8);
        }
        action->saved_summoning_item = action->held_item;
        /* BYTES: The held item is read with an aligned word load. */
        item_word = *(s32 *)action->held_item;
        dispatch_callback = &check_player_damage_and_sleep;
        action->actor.action_callback.player_handler = dispatch_callback;
        /* BYTES: this slot is copied with an aligned word store. */
        *(s32 *)&held_item_record = item_word;
        return;
    case PLAYER_HATCH_WAIT_INPUT:
        sprite_flags = sprite->flags;
        if (!(sprite_flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            DungeonGlobalStatus *control_state = &g_dungeon_status;
            control_state->flags |= TURN_INPUT_HELD;
        } else {
            sprite->flags = sprite_flags | (SPRITE_ANIM_DONE | SPRITE_ANIM_PAUSED);
        }
        if (g_dungeon_status.flags & TURN_INPUT_HELD) {
            return;
        }
        use_item = 0;
        if (GAME_STATE->log.head.flags & LOG_PLAYBACK) {
            input_command = read_next_action_log_entry();
            if (input_command == NULL) {
                build_hud_button_label_widget(0x22, 0xF2, 0xBA, 0x105, 0, 8);
                build_hud_button_label_widget(0x23, 0xE0, 0xCE, 0x104, 1, 8);
                return;
            }
            command = input_command->action & LOG_ACTION_CODE_MASK;
            active_actor_command_code = command;
            if (command != LOG_ACTION_HATCH_TURN) {
                step_back_action_log();
                sprite->frameTable = familiar_save_alt_frames;
                set_sprite_animation_frame(sprite, familiar_save_alt_frames[VIEW_DIRECTION(actor->creature.facing)],
                    0, 1);
                sprite->flags &= ~SPRITE_ANIM_PAUSED;
                action->actor.action_callback.handler = NULL;
                action->actor.action_phase = PLAYER_HATCH_STOP;
                return;
            }
            use_item = 1;
        } else if (work->buttons & PAD_CROSS) {
            use_item = 1;
        }
        use_item_test = use_item;
        if (use_item_test != 0) {
            append_packed_action_record(actor, LOG_ACTION_HATCH_TURN, 0, 0);
            play_sound_if_enabled(0x500);
            sprite->flags = sprite->flags & (~(SPRITE_ANIM_DONE | SPRITE_ANIM_PAUSED));
            action->actor.action_phase = PLAYER_HATCH_SPEND_TURN;
            wear = (generate_random_value() & 3) + 1;
            used_item = action->held_item;
            used_item->amount -= wear;
            worn_item = action->held_item;
            if (worn_item->amount <= 0) {
                worn_item->amount = 0;
                sprite->frameTable = familiar_save_alt_frames;
                set_sprite_animation_frame(sprite, familiar_save_alt_frames[VIEW_DIRECTION(actor->creature.facing)],
                    0, 1);
                sprite->flags &= ~SPRITE_ANIM_PAUSED;
                action->actor.action_phase = PLAYER_HATCH_HOLD_UP;
                actor->creature.action_param = find_table_value_index(action->held_item);
            }
            create_actor_value_popup(POPUP_PERCENT | 4, actor, 0x64 - action->held_item->amount, 0);
            return;
        }
        cancel_test = GAME_STATE->log.head.flags & LOG_PLAYBACK;
        if (cancel_test) {
            return;
        }
        cancel_test = work->pressed_buttons & PAD_CIRCLE;
        if (cancel_test == 0) {
            return;
        }
        append_packed_action_record(actor, LOG_ACTION_HATCH_STOP, 0, 0);
        sprite->frameTable = familiar_save_alt_frames;
        set_sprite_animation_frame(sprite, familiar_save_alt_frames[VIEW_DIRECTION(actor->creature.facing)], 0, 1);
        sprite->flags &= ~SPRITE_ANIM_PAUSED;
        play_sound_if_enabled(AUDIO_CANCEL);
        action->actor.action_callback.handler = NULL;
        action->actor.action_phase = PLAYER_HATCH_STOP;
        return;
    case PLAYER_HATCH_SPEND_TURN:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        if (!(g_dungeon_status.flags & TURN_COUNT_DUE)) {
            advance_party_turn_fractions(actor->creature.next_actor_header);
            advance_non_party_turn_fractions(actor->creature.next_actor_header);
            g_dungeon_status.flags |= TURN_ACTORS_DUE | TURN_PLAYER_ACTED | TURN_COUNT_DUE;
        }
        action->actor.action_phase = PLAYER_HATCH_WAIT_INPUT;
        return;
    case PLAYER_HATCH_STOP:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        clear_item_slot(&held_item_record);
        input_callback = handle_player_input;
        event_flags = dungeon_floor_flags & ~FLOOR_MENU_BLOCKED;
        action->actor.action_callback.player_handler = input_callback;
        dungeon_floor_flags = event_flags;
        return;
    case PLAYER_HATCH_HOLD_UP:
        item_effect = begin_holding_item(action, position, sprite, &held_item_record);
        if (item_effect == NULL) {
            return;
        }
        item_state = NODE_BODY(item_effect);
        item_state->expiry_mode = 2;
        action->actor.action_id = PLAYER_STATE_HATCH_EGG;
        action->actor.action_phase = PLAYER_HATCH_BURST;
        return;
    case PLAYER_HATCH_BURST:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        if (get_sprite_attachment_offset(sprite->source, sprite, &spawn_offset, 0) == 0) {
            spawn_offset.vx = spawn_offset.vy = 0;
            spawn_offset.vz = 0 - (*entity_height_offsets);
        }
        spawn_directed_and_scattered_particles(position->x.w.i + spawn_offset.vx, position->y.w.i + spawn_offset.vy,
            position->z.w.i + spawn_offset.vz);
        action->actor.action_phase++;
        return;
    case PLAYER_HATCH_CREATE_MONSTER:
        spawn_item = action->saved_summoning_item;
        entity_spawn_variant_code = 1;
        creature_variant = find_or_retain_sprite_resource_slot(spawn_item->subtype, MONSTER_SLOT_SUMMONED);
        summoned = load_monster_code_module(action->saved_summoning_item->subtype, creature_variant, 1)(MONSTER_SPAWN_HELPER, sprite->tile_x, sprite->tile_y,
            actor->creature.ground_height - 0x20);
        if (summoned == NULL) {
            return;
        }
        set_packed_2bit_flag(summoned->creature.species, 0);
        unmark_selected_item(action->saved_summoning_item);
        creature_sprite = NODE_HEADER(summoned)->sprite;
        update_map_cell_flags_with_item_limit(creature_sprite->tile_x, creature_sprite->tile_y, TILE_PLAYER_SIDE_COUNT_MASK);
        if (get_sprite_attachment_offset(sprite->source, sprite, &spawn_offset, 0) == 0) {
            spawn_offset.vx = spawn_offset.vy = 0;
            spawn_offset.vz = 0 - (*entity_height_offsets);
        }
        creature_pos = NODE_HEADER(summoned)->position;
        creature_pos->x.w.i = position->x.w.i + spawn_offset.vx;
        creature_pos->y.w.i = position->y.w.i + spawn_offset.vy;
        spawn_height = position->z.w.i + spawn_offset.vz;
        creature_pos->z.w.i = spawn_height;
        summoned->creature.ground_height = spawn_height;
        actor->creature.target = summoned;
        init_monster_from_stats(summoned, summoned->creature.species);
        apply_actor_template_and_class(summoned, summoned->creature.species, 0);
        summoned->creature.town_monster_slot = TOWN_MONSTER_NONE;
        summoned->creature.target = actor;
        summoned->creature.state_flags |= ACTOR_LIFTED;
        summoned->creature.property_flags |= ACTOR_MOTION_HELD | ACTOR_PARTY_MEMBER;
        linked_creature = actor->creature.target;
        linked_creature->action_state_flags |= ACTION_NO_GRAVITY | ACTION_NO_LANDING;
        strcpy(summoned->creature.name, get_default_creature_name(summoned->creature.species));
        experience = level_experience_table[dungeon_player_actor->creature.level];
        level_thresholds = level_experience_table + 1;
        summoned->creature.experience = experience;
        if (experience >= level_thresholds[summoned->creature.level]) {
            level_table = level_thresholds;
            do {
                raise_entity_level(summoned, 0);
            } while (level_table[summoned->creature.level] <= (u32) summoned->creature.experience);
        }
        summoned->creature.hp = summoned->creature.max_hp;
        summoned->creature.current_attack = summoned->creature.base_attack;
        summoned->creature.current_defense = summoned->creature.base_defense;
        if (!(GAME_STATE->log.head.flags & LOG_PLAYBACK)) {
            DungeonGlobalStatus *summon_control;
            dungeon_event_pending_flag = 1;
            summon_control = &g_dungeon_status;
            summon_control->activity_counts.parts.pending_action_count++;
        }
        message_start = get_unused_text_buffer();
        message_end = expand_text_control_codes(creature_summon_suffix_text, append_entity_display_text(summoned, expand_text_control_codes(creature_summon_infix_text,
            expand_text_control_codes(monster_species_table[0][summoned->creature.species].name,
            write_text_byte_and_advance(SCRIPT_OP_CLEAR_TEXT_WINDOW, message_start)))));
        if (!(GAME_STATE->log.head.flags & LOG_PLAYBACK)) {
            message_end = copy_four_text_bytes(clear_counted_action_address, write_text_byte_and_advance(SCRIPT_OP_CALL_NATIVE, write_text_byte_and_advance(SCRIPT_OP_WAIT_BUTTON, message_end)));
        }
        clear_byte_and_advance(message_end);
        display_text_with_fullwidth_adjustment(message_start);
        action->actor.action_timer = 0x20;
        action->actor.action_phase++;
        if (!(GAME_STATE->log.head.flags & LOG_PLAYBACK)) {
            summon_state = &g_dungeon_status;
            if ((s16) summon_state->activity_counts.parts.pending_action_count < 2) {
                return;
            }
            summon_state->activity_counts.parts.pending_action_count--;
            return;
        }
        summon_state = &g_dungeon_status;
        if ((s16)summon_state->activity_counts.parts.pending_action_count <= 0) {
            return;
        }
        summon_state->activity_counts.parts.pending_action_count--;
        return;
    case PLAYER_HATCH_SHOW_MONSTER:
        if ((s16)g_dungeon_status.activity_counts.parts.pending_action_count != 0) {
            return;
        }
        action->actor.action_timer--;
        if (action->actor.action_timer > 0) {
            if (!(sprite->flags & SPRITE_OFFSCREEN)) {
                if (work->pressed_buttons == 0) {
                    return;
                }
            }
        }
        sprite->frameTable = familiar_summon_frames;
        direction_anim = familiar_summon_frames + VIEW_DIRECTION(actor->creature.facing);
        set_sprite_animation_frame(sprite, *direction_anim, 0, 1);
        action->actor.action_phase++;
        return;
    case PLAYER_HATCH_STORE:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        sprite->frameTable = familiar_save_restore_frames;
        set_sprite_animation_frame(sprite, familiar_save_restore_frames[VIEW_DIRECTION(actor->creature.facing)], 0, 1);
        sprite->flags |= SPRITE_UPLOAD_ALWAYS;
        create_familiar_deployment_effect_with_owner_state(action, position, sprite);
        create_familiar_deployment_overlay(action, position, sprite);
        save_slot = find_free_familiar_record_slot();
        item_entry = GAME_STATE->item_list[actor->creature.action_param];
        item_entry->kind = ITEM_KIND_FAMILIAR;
        species = action->saved_summoning_item->subtype;
        item_entry->flags = save_slot;
        item_entry->amount = 0;
        item_entry->subtype = species;
        familiar_record_slots[save_slot] = save_data = &familiar_record_storage[save_slot];
        *save_data = actor->creature.target->creature;
        stored_creature = actor->creature.target;
        stored_creature->creature.state_flags |= ACTOR_LEAVE_PENDING;
        hidden_creature = actor->creature.target;
        hidden_creature->creature.property_flags &= ~ACTOR_MOTION_HELD;
        play_sound_if_enabled(AUDIO_FAMILIAR_MAGIC);
        action->actor.action_phase++;
        return;
    case PLAYER_HATCH_WAIT_SHRINK:
        finished_creature = actor->creature.target;
        finished_actor = actor->creature.target;
        if (!(finished_actor->creature.state_flags & ACTOR_SHRINK_DONE)) {
            return;
        }
        unlink_entity_node(finished_creature);
        item_entry = GAME_STATE->item_list[actor->creature.action_param];
        saved_creature = familiar_record_slots[item_entry->flags & FAMILIAR_RECORD_MASK];
        saved_creature->creature.property_flags &= ~ACTOR_PARTY_MEMBER;
        release_value = actor->creature.target;
        NODE_HEADER(release_value)->flags |= NODE_REMOVE;
        object_removal_flags |= OBJECT_REMOVE_PENDING;
        sprite->frameTable = familiar_save_frames;
        direction_anim = familiar_save_frames + VIEW_DIRECTION(actor->creature.facing);
        set_sprite_animation_frame(sprite, *direction_anim, 0, 1);
read_next_state:
        action->actor.action_phase++;
        return;
    case PLAYER_HATCH_FINISH:
        final_flags = sprite->flags;
        if (!(final_flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        sprite->flags = final_flags & ~SPRITE_UPLOAD_ALWAYS;
        action->actor.action_callback.player_handler = handle_player_input;
        return;
    default:
        return;
    }
}
