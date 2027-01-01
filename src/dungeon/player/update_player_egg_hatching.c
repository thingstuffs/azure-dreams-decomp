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
#include "dungeon/monster/monster_resource_slots.h"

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
#include "dungeon/player/item_slot_lookup_and_numbering.h"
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
#include "shared/monster_ids.h"

/* ActorRecord.action_phase of PLAYER_STATE_HATCH_EGG. */
enum PlayerHatchPhase {
    PLAYER_HATCH_TURN = 0, /* turn to the camera */
    PLAYER_HATCH_RAISE_EGG = 1, /* Wait for a loop, the end of the animation or an off-screen sprite. Show both buttons outside playback. */
    PLAYER_HATCH_WAIT_INPUT = 2, /* wait for a button: spend a turn on the egg or stop */
    PLAYER_HATCH_SPEND_TURN = 3, /* wait for the end of the frames, let the others act, go back to WAIT_INPUT */
    PLAYER_HATCH_STOP = 4, /* wait for the end of the frames, then give control back */
    PLAYER_HATCH_HOLD_UP = 5, /* hold the used-up egg up */
    PLAYER_HATCH_BURST = 6, /* wait for the end of the frames, then scatter particles */
    PLAYER_HATCH_CREATE_MONSTER = 7, /* create the monster, raise it to the level of the player and show the message */
    PLAYER_HATCH_SHOW_MONSTER = 8, /* After pending actions finish, wait up to 32 ticks. A button press or an off-screen sprite ends the wait early. */
    PLAYER_HATCH_STORE = 9, /* wait for the end of the frames, then store the monster as a familiar */
    PLAYER_HATCH_WAIT_SHRINK = 10, /* wait until the monster has shrunk, then remove its body */
    PLAYER_HATCH_FINISH = 11, /* wait for the end of the frames, then give control back */
};

#define GET_EGG_SPAWN_OFFSET(frame, offset) { \
    if (get_sprite_attachment_offset((frame)->source, (frame), &(offset), 0) == NULL) { \
        (offset).vx = (offset).vy = 0; \
        (offset).vz = -entity_height_offsets[MONSTER_PLAYER]; \
    } \
}

/* Runs the player's egg hatching: turns are spent on the egg until it hatches or the player stops; the hatchling is
 * stored as a familiar in the egg's slot. */
void update_player_egg_hatching(
    PlayerRecord *player,
    ObjectPosition *position,
    SpriteFrameState *sprite,
    ActorRecord *actor) {
    SVECTOR spawn_offset;
    s16 spawn_height;
    MonsterResourceSlot *resource_slot;
    void *message_start;
    s32 wear;
    s32 floor_flags;
    s32 item_word;
    s16 use_item;
    u8 *message_end;
    s32 save_slot;
    u8 command;
    u16 sprite_flags;
    u16 final_flags;
    u32 experience;
    DungeonItemEntry *spawn_item;
    u8 species;
    ObjectPosition *creature_pos;
    DungeonItemEntry *item_entry;
    ActorRecord *shrinking_actor;
    FamiliarRecord *saved_familiar;
    ActionLogEntry *input_command;
    ObjectNodeHeader *item_effect;
    HeldItemAttachment *item_state;
    ActorRecord *summoned;
    SpriteFrameState *creature_sprite;
    ActorRecord *linked_creature;
    FamiliarRecord *save_data;
    GameWork *work = &g_game_work;
    PlayerActionHandler dispatch_callback;
    s32 playback_flag;
    s32 circle_pressed;
    PlayerActionHandler input_callback;

    switch (player->actor.action_phase) {
    case PLAYER_HATCH_TURN:
        if (VIEW_DIRECTION(actor->creature.facing) == VIEW_DIRECTION_FRONT) {
            sprite->frameTable = item_interaction_start_direction_frames;
            set_sprite_animation_frame(sprite,
                                       item_interaction_start_direction_frames[VIEW_DIRECTION(actor->creature.facing)],
                                       0, PLAYER_SPRITE_SLOT);
            player->actor.action_timer = 18;
            player->actor.action_phase++;
            return;
        }
        actor->creature.facing += ANGLE_STEP;
        return;
    case PLAYER_HATCH_RAISE_EGG:
        player->actor.action_timer--;
        if (player->actor.action_timer == 0) {
            play_sound_if_enabled(AUDIO_VERTICAL_MOTION);
        }
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        sprite->frameTable = item_interaction_followup_direction_frames;
        set_sprite_animation_frame(sprite,
                                   item_interaction_followup_direction_frames[VIEW_DIRECTION(actor->creature.facing)],
                                   0, PLAYER_SPRITE_SLOT);
        player->actor.action_phase++;
        if (!(GAME_STATE->log.head.flags & LOG_PLAYBACK)) {
            build_hud_button_label_widget(HUD_BUTTON_CIRCLE, 242, 186, HUD_STYLE_HATCH_STOP, HUD_LAYOUT_NORMAL, 8);
            build_hud_button_label_widget(HUD_BUTTON_CROSS, 224, 206, HUD_STYLE_HATCH_TURN, HUD_LAYOUT_MIRRORED, 8);
        }
        player->saved_summoning_item = player->action_item;
        /* BYTES: The held item is read with an aligned word load. */
        item_word = *(s32 *)player->action_item;
        dispatch_callback = &check_player_damage_and_sleep;
        player->actor.action_callback.player_handler = dispatch_callback;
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
                build_hud_button_label_widget(HUD_BUTTON_CIRCLE, 242, 186, HUD_STYLE_HATCH_STOP, HUD_LAYOUT_NORMAL,
                                              8);
                build_hud_button_label_widget(HUD_BUTTON_CROSS, 224, 206, HUD_STYLE_HATCH_TURN, HUD_LAYOUT_MIRRORED,
                                              8);
                return;
            }
            command = input_command->action & LOG_ACTION_CODE_MASK;
            active_actor_command_code = command;
            if (command != LOG_ACTION_HATCH_TURN) {
                step_back_action_log();
                sprite->frameTable = familiar_save_alt_frames;
                set_sprite_animation_frame(sprite, familiar_save_alt_frames[VIEW_DIRECTION(actor->creature.facing)],
                                           0, PLAYER_SPRITE_SLOT);
                sprite->flags &= ~SPRITE_ANIM_PAUSED;
                player->actor.action_callback.handler = NULL;
                player->actor.action_phase = PLAYER_HATCH_STOP;
                return;
            }
            use_item = 1;
        } else if (work->controller.held & PAD_CROSS) {
            use_item = 1;
        }
        if (use_item != 0) {
            append_packed_action_record(actor, LOG_ACTION_HATCH_TURN, 0, 0);
            play_sound_if_enabled(AUDIO_HATCH_TURN);
            sprite->flags &= ~(SPRITE_ANIM_DONE | SPRITE_ANIM_PAUSED);
            player->actor.action_phase = PLAYER_HATCH_SPEND_TURN;
            wear = (generate_random_value() & 3) + 1;
            player->action_item->amount -= wear;
            if (player->action_item->amount <= 0) {
                player->action_item->amount = 0;
                sprite->frameTable = familiar_save_alt_frames;
                set_sprite_animation_frame(sprite, familiar_save_alt_frames[VIEW_DIRECTION(actor->creature.facing)],
                                           0, PLAYER_SPRITE_SLOT);
                sprite->flags &= ~SPRITE_ANIM_PAUSED;
                player->actor.action_phase = PLAYER_HATCH_HOLD_UP;
                actor->creature.action_param = find_table_value_index(player->action_item);
            }
            create_actor_value_popup(POPUP_PERCENT | POPUP_PALETTE_HEAL_OR_EGG, actor,
                                     0x64 - player->action_item->amount, POPUP_FADE_OUT);
            return;
        }
        playback_flag = GAME_STATE->log.head.flags & LOG_PLAYBACK;
        if (playback_flag) {
            return;
        }
        circle_pressed = work->controller.pressed & PAD_CIRCLE;
        if (circle_pressed == 0) {
            return;
        }
        append_packed_action_record(actor, LOG_ACTION_HATCH_STOP, 0, 0);
        sprite->frameTable = familiar_save_alt_frames;
        set_sprite_animation_frame(sprite, familiar_save_alt_frames[VIEW_DIRECTION(actor->creature.facing)], 0,
                                   PLAYER_SPRITE_SLOT);
        sprite->flags &= ~SPRITE_ANIM_PAUSED;
        play_sound_if_enabled(AUDIO_CANCEL);
        player->actor.action_callback.handler = NULL;
        player->actor.action_phase = PLAYER_HATCH_STOP;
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
        player->actor.action_phase = PLAYER_HATCH_WAIT_INPUT;
        return;
    case PLAYER_HATCH_STOP:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        clear_item_slot(&held_item_record);
        input_callback = handle_player_input;
        floor_flags = dungeon_floor_flags & ~FLOOR_MENU_BLOCKED;
        player->actor.action_callback.player_handler = input_callback;
        dungeon_floor_flags = floor_flags;
        return;
    case PLAYER_HATCH_HOLD_UP:
        item_effect = begin_holding_item(player, position, sprite, &held_item_record);
        if (item_effect == NULL) {
            return;
        }
        item_state = NODE_BODY(item_effect);
        item_state->expiry_mode = HELD_EXPIRE_REMOVE;
        player->actor.action_id = PLAYER_STATE_HATCH_EGG;
        player->actor.action_phase = PLAYER_HATCH_BURST;
        return;
    case PLAYER_HATCH_BURST:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        GET_EGG_SPAWN_OFFSET(sprite, spawn_offset);
        spawn_directed_and_scattered_particles(position->x.w.i + spawn_offset.vx, position->y.w.i + spawn_offset.vy,
                                               position->z.w.i + spawn_offset.vz);
        player->actor.action_phase++;
        return;
    case PLAYER_HATCH_CREATE_MONSTER:
        spawn_item = player->saved_summoning_item;
        entity_spawn_variant_code = 1;
        resource_slot = find_or_retain_sprite_resource_slot(spawn_item->subtype, MONSTER_SLOT_SUMMONED);
        summoned = load_monster_code_module(player->saved_summoning_item->subtype, resource_slot, MONSTER_MODULE_WAIT)(
            MONSTER_SPAWN_HELPER, sprite->tile_x, sprite->tile_y, actor->creature.ground_height - 32);
        if (summoned == NULL) {
            return;
        }
        set_packed_2bit_flag(summoned->creature.species, CATALOG_MARK_AVAILABLE);
        unmark_selected_item(player->saved_summoning_item);
        creature_sprite = NODE_HEADER(summoned)->sprite;
        update_map_cell_flags_with_item_limit(creature_sprite->tile_x, creature_sprite->tile_y,
                                              TILE_PLAYER_SIDE_COUNT_MASK);
        GET_EGG_SPAWN_OFFSET(sprite, spawn_offset);
        creature_pos = NODE_HEADER(summoned)->position;
        creature_pos->x.w.i = position->x.w.i + spawn_offset.vx;
        creature_pos->y.w.i = position->y.w.i + spawn_offset.vy;
        spawn_height = position->z.w.i + spawn_offset.vz;
        creature_pos->z.w.i = spawn_height;
        summoned->creature.ground_height = spawn_height;
        actor->creature.target = summoned;
        init_monster_from_stats(summoned, summoned->creature.species);
        apply_actor_template_and_class(summoned, summoned->creature.species, NULL);
        summoned->creature.town_monster_slot = TOWN_MONSTER_NONE;
        summoned->creature.target = actor;
        summoned->creature.state_flags |= ACTOR_LIFTED;
        summoned->creature.property_flags |= ACTOR_MOTION_HELD | ACTOR_PARTY_MEMBER;
        linked_creature = actor->creature.target;
        linked_creature->action_state_flags |= ACTION_NO_GRAVITY | ACTION_NO_LANDING;
        strcpy(summoned->creature.name, get_default_creature_name(summoned->creature.species));
        experience = level_experience_table[dungeon_player_actor->actor.creature.level];
        summoned->creature.experience = experience;
        while (level_experience_table[summoned->creature.level + 1] <= (u32)summoned->creature.experience) {
            raise_entity_level(summoned, LEVEL_UP_NO_MESSAGE);
        }
        summoned->creature.hp = summoned->creature.max_hp;
        summoned->creature.current_attack = summoned->creature.base_attack;
        summoned->creature.current_defense = summoned->creature.base_defense;
        if (!(GAME_STATE->log.head.flags & LOG_PLAYBACK)) {
            dungeon_event_pending_flag = 1;
            g_dungeon_status.activity_counts.parts.pending_action_count++;
        }
        message_start = get_unused_text_buffer();
        message_end = expand_text_control_codes(
            creature_summon_suffix_text,
            append_entity_display_text(
                summoned, expand_text_control_codes(
                              creature_summon_infix_text,
                              expand_text_control_codes(
                                  monster_species_table[0][summoned->creature.species].name,
                                  write_text_byte_and_advance(SCRIPT_OP_CLEAR_TEXT_WINDOW, message_start)))));
        if (!(GAME_STATE->log.head.flags & LOG_PLAYBACK)) {
            message_end = copy_four_text_bytes(
                clear_counted_action_address,
                write_text_byte_and_advance(SCRIPT_OP_CALL_NATIVE,
                                            write_text_byte_and_advance(SCRIPT_OP_WAIT_BUTTON, message_end)));
        }
        clear_byte_and_advance(message_end);
        display_text_with_fullwidth_adjustment(message_start);
        player->actor.action_timer = 32;
        player->actor.action_phase++;
        if (!(GAME_STATE->log.head.flags & LOG_PLAYBACK)) {
            if ((s16)g_dungeon_status.activity_counts.parts.pending_action_count < 2) {
                return;
            }
            g_dungeon_status.activity_counts.parts.pending_action_count--;
            return;
        }
        if ((s16)g_dungeon_status.activity_counts.parts.pending_action_count <= 0) {
            return;
        }
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        return;
    case PLAYER_HATCH_SHOW_MONSTER:
        if ((s16)g_dungeon_status.activity_counts.parts.pending_action_count != 0) {
            return;
        }
        player->actor.action_timer--;
        if (player->actor.action_timer > 0) {
            if (!(sprite->flags & SPRITE_OFFSCREEN)) {
                if (work->controller.pressed == 0) {
                    return;
                }
            }
        }
        sprite->frameTable = familiar_summon_frames;
        set_sprite_animation_frame(sprite, familiar_summon_frames[VIEW_DIRECTION(actor->creature.facing)], 0,
                                   PLAYER_SPRITE_SLOT);
        player->actor.action_phase++;
        return;
    case PLAYER_HATCH_STORE:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        sprite->frameTable = familiar_save_restore_frames;
        set_sprite_animation_frame(sprite, familiar_save_restore_frames[VIEW_DIRECTION(actor->creature.facing)], 0,
                                   PLAYER_SPRITE_SLOT);
        sprite->flags |= SPRITE_UPLOAD_ALWAYS;
        create_familiar_deployment_effect_with_owner_state(&player->actor, position, sprite);
        create_familiar_deployment_overlay(&player->actor, position, sprite);
        save_slot = find_free_familiar_record_slot();
        item_entry = GAME_STATE->item_list[actor->creature.action_param];
        item_entry->kind = ITEM_KIND_FAMILIAR;
        species = player->saved_summoning_item->subtype;
        item_entry->flags = save_slot;
        item_entry->amount = 0;
        item_entry->subtype = species;
        familiar_record_slots[save_slot] = save_data = &familiar_record_storage[save_slot];
        *save_data = actor->creature.target->creature;
        actor->creature.target->creature.state_flags |= ACTOR_LEAVE_PENDING;
        actor->creature.target->creature.property_flags &= ~ACTOR_MOTION_HELD;
        play_sound_if_enabled(AUDIO_FAMILIAR_MAGIC);
        player->actor.action_phase++;
        return;
    case PLAYER_HATCH_WAIT_SHRINK:
        shrinking_actor = actor->creature.target;
        if (!(shrinking_actor->creature.state_flags & ACTOR_SHRINK_DONE)) {
            return;
        }
        unlink_entity_node(shrinking_actor);
        item_entry = GAME_STATE->item_list[actor->creature.action_param];
        saved_familiar = familiar_record_slots[item_entry->flags & FAMILIAR_RECORD_MASK];
        saved_familiar->property_flags &= ~ACTOR_PARTY_MEMBER;
        NODE_HEADER(actor->creature.target)->flags |= NODE_REMOVE;
        object_removal_flags |= OBJECT_REMOVE_PENDING;
        sprite->frameTable = familiar_save_frames;
        set_sprite_animation_frame(sprite, familiar_save_frames[VIEW_DIRECTION(actor->creature.facing)], 0,
                                   PLAYER_SPRITE_SLOT);
        player->actor.action_phase++;
        return;
    case PLAYER_HATCH_FINISH:
        final_flags = sprite->flags;
        if (!(final_flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        sprite->flags = final_flags & ~SPRITE_UPLOAD_ALWAYS;
        player->actor.action_callback.player_handler = handle_player_input;
        return;
    default:
        return;
    }
}
