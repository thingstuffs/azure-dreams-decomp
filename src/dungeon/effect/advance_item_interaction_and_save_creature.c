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
#include "m2c_compat.h"

#include "records/Rec_func_8008ACDC_arg0.h"
#include "records/Rec_D_80082E80.h"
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

typedef struct {
    s32 words[35];
} CreatureSave;


typedef struct S_func_800B1364_5 {
    u8 pad_00[0x11];
    u8 unk_11;
    u8 pad_12[0x1];
    u8 unk_13;
    s32 unk_14;
    u32 unk_18;
    s32 unk_1C;
    u8 pad_20[0x6];
    u8 unk_26;
    u8 unk_27;
    u8 unk_28;
    u8 unk_29;
    u8 pad_2A[0x19];
    u8 unk_43;
    u8 pad_44[0x1C];
    void *unk_60;
    u8 pad_64[0x4];
    u8 unk_68;
    u8 unk_69;
    u8 pad_6A[0x1E];
    s16 unk_88;
    u8 pad_8A[0xE];
    u8 pad_98[2];
} S_func_800B1364_5;

typedef struct S_func_800B1364_7 {
    u8 pad_00[0x2];
    u16 unk_02;
    u8 pad_04[0x4];
    s32 unk_08;
    u8 pad_0C[0x4];
    s32 unk_10;
} S_func_800B1364_7;


typedef struct S_func_800B1364_11 {
    u8 pad_00[0x1];
    u8 unk_01;
} S_func_800B1364_11;

typedef struct S_func_800B1364_15 {
    s32 unk_00;
} S_func_800B1364_15;

typedef struct S_func_800B1364_19 {
    u16 unk_00;
} S_func_800B1364_19;

/* cfail-repair: tf7-phase1-cache-v3 */
#include "engine/graphics.h"
struct EntityLinkNode;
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


extern s32 D_800814A0;
extern u8 active_actor_command_code;
extern void *familiar_record_slots[];
extern u8 familiar_record_storage[];

/* Advances the item interaction, spawning, initializing, and saving a linked creature. */
void advance_item_interaction_and_save_creature(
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
    u16 sound_timer;
    u16 wait_timer;
    u16 sprite_flags;
    u16 final_flags;
    u32 experience;
    DungeonItemEntry *used_item;
    DungeonItemEntry *spawn_item;
    DungeonItemEntry *worn_item;
    u8 *direction_anim;
    GameWork *view_base;
    u8 state;
    u8 species;
    u8 next_state;
    ObjectPosition *creature_pos;
    DungeonGlobalStatus *summon_state;
    DungeonItemEntry *item_entry;
    S_func_800B1364_5 *stored_creature;
    struct EntityLinkNode *finished_creature;
    ActorRecord *finished_actor;
    S_func_800B1364_5 *saved_creature;
    S_func_800B1364_11 *input_command;
    HeldItemAttachmentNode *item_effect;
    ActorRecord *creature;
    SpriteFrameState *creature_sprite;
    ActorRecord *linked_creature;
    u32 *level_thresholds;
    u32 *level_table;
    void *save_data;
    S_func_800B1364_5 *hidden_creature;
    S_func_800B1364_19 *release_value;
    S_func_800B1364_7 *global_state = (S_func_800B1364_7 *)((s32 *)&g_game_work.draw_buffer);

    state = action->actor.action_phase;
    switch ((u32)(state)) {
    case 0:
    {
        view_base = &g_game_work;
        if ((((s32) (view_base->view.camera_rotation.parts.viewAngle + actor->facing + 0x100) >> 9) & 7) == 2) {
            sprite->frameTable = item_interaction_start_direction_frames;
            set_sprite_animation_frame(sprite, item_interaction_start_direction_frames[((s32) (view_base->view.camera_rotation.parts.viewAngle + actor->facing
                + 0x100) >> 9) & 7], 0, 1);
            next_state = action->actor.action_phase;
            action->actor.action_timer = 0x12U;
            action->actor.action_phase = (u8) (next_state + 1);
            return;
        }
    }
        actor->facing = (s16) ((u16) actor->facing + 0x200);
        return;
    case 1:
        sound_timer = action->actor.action_timer - 1;
        action->actor.action_timer = sound_timer;
        if ((sound_timer << 0x10) == 0) {
            play_sound_if_enabled(0x701);
        }
        if (!(sprite->flags & 0xE000)) {
            return;
        }
        sprite->frameTable = item_interaction_followup_direction_frames;
        set_sprite_animation_frame(sprite, item_interaction_followup_direction_frames[((s32) (g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100) >> 9) & 7], 0, 1);
        action->actor.action_phase = (u8) (action->actor.action_phase + 1);
        if (!(GAME_STATE->log.head.flags & 1)) {
            build_floating_number_widget(0x22, 0xF2, 0xBA, 0x105, 0, 8);
            build_floating_number_widget(0x23, 0xE0, 0xCE, 0x104, 1, 8);
        }
        {
            DungeonItemEntry *item;
            void *callback;
            item = action->held_item;
            action->saved_summoning_item = item;
            /* BYTES: The held item is read with an aligned word load. */
            item_word = *(s32 *)action->held_item;
            callback = &dispatch_actor_state_handler;
            action->actor.unk_8C.address = callback;
            /* BYTES: this slot is copied with an aligned word store. */
            *(s32 *)&held_item_record = item_word;
            return;
        }
    case 2:
        sprite_flags = sprite->flags;
        if (!(sprite_flags & 0xE000)) {
            DungeonGlobalStatus *control_state = &g_dungeon_status;
            control_state->flags = (u16) (control_state->flags | 4);
        } else {
            sprite->flags = sprite_flags | 0x6800;
        }
        if (g_dungeon_status.flags & 4) {
            return;
        }
        use_item = 0;
        if (GAME_STATE->log.head.flags & 1) {
            input_command = advance_monster_timed_sequence();
            if (input_command == NULL) {
                build_floating_number_widget(0x22, 0xF2, 0xBA, 0x105, 0, 8);
                build_floating_number_widget(0x23, 0xE0, 0xCE, 0x104, 1, 8);
                return;
            }
            command = input_command->unk_01 & 0xF8;
            active_actor_command_code = command;
            if (command != 0x60) {
                read_monster_script_entry();
                sprite->frameTable = familiar_save_alt_frames;
                set_sprite_animation_frame(sprite, familiar_save_alt_frames[((s32) (g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100) >> 9) & 7],
                    0, 1);
                sprite->flags = sprite->flags & 0xF7FF;
                action->actor.unk_8C.address = NULL;
                action->actor.action_phase = 4U;
                return;
            }
            use_item = 1;
        } else if (global_state->unk_08 & 0x40) {
            use_item = 1;
        }
        use_item_test = use_item;
        if (use_item_test != 0) {
            append_packed_action_record(actor, 0x60, 0, 0);
            play_sound_if_enabled(0x500);
            sprite->flags = sprite->flags & 0x97FF;
            action->actor.action_phase = 3U;
            wear = (generate_random_value() & 3) + 1;
            used_item = action->held_item;
            used_item->amount = (s8) (used_item->amount - wear);
            worn_item = action->held_item;
            if (worn_item->amount <= 0) {
                worn_item->amount = 0U;
                sprite->frameTable = familiar_save_alt_frames;
                set_sprite_animation_frame(sprite, familiar_save_alt_frames[((s32) (g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100) >> 9) & 7],
                    0, 1);
                sprite->flags = sprite->flags & 0xF7FF;
                action->actor.action_phase = 5U;
                actor->unk_8A = find_table_value_index(action->held_item);
            }
            create_actor_value_popup(0xA4, actor, (s16) (0x64 - action->held_item->amount), 0);
            return;
        }
        {
            s32 cancel_test;
            cancel_test = GAME_STATE->log.head.flags & 1;
            if (cancel_test) {
                return;
            }
            cancel_test = global_state->unk_10 & 0x20;
            if (cancel_test == 0) {
                return;
            }
        }
        append_packed_action_record(actor, 0xA8, 0, 0);
        sprite->frameTable = familiar_save_alt_frames;
        set_sprite_animation_frame(sprite, familiar_save_alt_frames[((s32) (g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100) >> 9) & 7], 0, 1);
        sprite->flags = sprite->flags & 0xF7FF;
        play_sound_if_enabled(0x515);
        action->actor.unk_8C.address = NULL;
        action->actor.action_phase = 4U;
        return;
    case 3:
        if (!(sprite->flags & 0xE000)) {
            return;
        }
        global_state = (S_func_800B1364_7 *)&g_dungeon_status.turn_scale;
        if (!(global_state->unk_02 & 2)) {
            process_unflagged_linked_entries_alt(actor->next_actor_header);
            process_unflagged_linked_entries(actor->next_actor_header);
            global_state->unk_02 = (u16) (global_state->unk_02 | 0x812);
        }
        action->actor.action_phase = 2U;
        return;
    case 4:
        if (!(sprite->flags & 0xE000)) {
            return;
        }
        clear_item_slot(&held_item_record);
        {
            void *callback = handle_player_input;
            event_flags = ((S_func_800B1364_15 *)&dungeon_floor_flags)->unk_00 & 0xFFDFFFFF;
            action->actor.unk_8C.address = callback;
            (*&dungeon_floor_flags) = event_flags;
        }
        return;
    case 5:
        item_effect = begin_holding_item(action, position, sprite, &held_item_record);
        if (item_effect == NULL) {
            return;
        }
        item_effect->attachment.expiry_mode = 2;
        action->actor.action_id = 0x22;
        action->actor.action_phase = 6U;
        return;
    case 6:
        if (!(sprite->flags & 0xE000)) {
            return;
        }
        if (resolve_record_orientation_or_fallback(sprite->source, sprite, &spawn_offset, 0) == 0) {
            spawn_offset.vy = 0;
            spawn_offset.vx = 0;
            spawn_offset.vz = 0 - (*entity_height_offsets);
        }
        spawn_directed_and_scattered_particles(position->x.w.i + spawn_offset.vx, position->y.w.i + spawn_offset.vy,
            position->z.w.i + spawn_offset.vz);
        action->actor.action_phase = (u8) (action->actor.action_phase + 1);
        return;
    case 7:
        spawn_item = action->saved_summoning_item;
        entity_spawn_variant_code = 1;
        creature_variant = find_or_retain_sprite_resource_slot(spawn_item->unk_00, 2);
        creature = load_monster_code_module(action->saved_summoning_item->unk_00, creature_variant, 1)(2, sprite->tile_x, sprite->tile_y,
            (s16) (actor->ground_height - 0x20));
        if (creature == NULL) {
            return;
        }
        set_packed_2bit_flag(creature->species, 0);
        unmark_selected_item(action->saved_summoning_item);
        creature_sprite = NODE_HEADER(creature)->sprite;
        update_map_cell_flags_with_item_limit(creature_sprite->tile_x, creature_sprite->tile_y, 0x300);
        if (resolve_record_orientation_or_fallback(sprite->source, sprite, &spawn_offset, 0) == 0) {
            spawn_offset.vy = 0;
            spawn_offset.vx = 0;
            spawn_offset.vz = 0 - (*entity_height_offsets);
        }
        creature_pos = NODE_HEADER(creature)->position;
        creature_pos->x.w.i = (s16) ((u16) position->x.w.i + (u16) spawn_offset.vx);
        creature_pos->y.w.i = (s16) ((u16) position->y.w.i + (u16) spawn_offset.vy);
        spawn_height = (u16) position->z.w.i + (u16) spawn_offset.vz;
        creature_pos->z.w.i = spawn_height;
        creature->ground_height = spawn_height;
        actor->target = creature;
        init_monster_from_stats(creature, creature->species);
        apply_actor_template_and_class(creature, creature->species, 0);
        creature->town_monster_slot = 0xFF;
        creature->target = actor;
        creature->flags1C = (s32) (creature->flags1C | ACTOR_LIFTED);
        creature->flags14 = (s32) (creature->flags14 | 0x104000);
        linked_creature = actor->target;
        linked_creature->action_state_flags = (u16) (linked_creature->action_state_flags | 0xC);
        strcpy((char *)creature->name, get_mode_table_entry(creature->species));
        experience = level_experience_table[dungeon_actor_ring_anchor->level];
        level_thresholds = level_experience_table + 1;
        creature->experience = experience;
        if (experience >= level_thresholds[creature->level]) {
            level_table = level_thresholds;
            do {
                raise_entity_level(creature, 0);
            } while (level_table[creature->level] <= (u32) creature->experience);
        }
        creature->hp = (u8) creature->max_hp;
        creature->current_attack = (u8) creature->base_attack;
        creature->current_defense = (u8) creature->base_defense;
        if (!(GAME_STATE->log.head.flags & 1)) {
            u16 summon_count;
            DungeonGlobalStatus *summon_control;
            dungeon_event_pending_flag = 1;
            summon_control = &g_dungeon_status;
            summon_count = ((u16)summon_control->activity_counts.parts.pending_action_count);
            summon_control->activity_counts.parts.pending_action_count = (u16) (summon_count + 1);
        }
        message_start = get_unused_text_buffer();
        message_end = expand_text_control_codes(creature_summon_suffix_text, append_entity_display_text(creature, expand_text_control_codes(creature_summon_infix_text,
            expand_text_control_codes(monster_species_table[0][creature->species].text_04,
            write_text_byte_and_advance(8, message_start)))));
        if (!(GAME_STATE->log.head.flags & 1)) {
            message_end = copy_four_text_bytes(familiar_defeat_text, write_text_byte_and_advance(0x4C, write_text_byte_and_advance(0x11, message_end)));
        }
        clear_byte_and_advance(message_end);
        display_text_with_fullwidth_adjustment(message_start);
        action->actor.action_timer = 0x20U;
        action->actor.action_phase = (u8) (action->actor.action_phase + 1);
        if (!(GAME_STATE->log.head.flags & 1)) {
            summon_state = &g_dungeon_status;
            if ((s16) ((u16)summon_state->activity_counts.parts.pending_action_count) < 2) {
                return;
            }
            summon_state->activity_counts.parts.pending_action_count = (u16) (((u16)summon_state->activity_counts.parts.pending_action_count) - 1);
            return;
        }
        summon_state = &g_dungeon_status;
        if (summon_state->activity_counts.parts.pending_action_count <= 0) {
            return;
        }
        summon_state->activity_counts.parts.pending_action_count = (s16) ((u16) summon_state->activity_counts.parts.pending_action_count - 1);
        return;
    case 8:
        if (g_dungeon_status.activity_counts.parts.pending_action_count != 0) {
            return;
        }
        wait_timer = action->actor.action_timer - 1;
        action->actor.action_timer = wait_timer;
        if ((wait_timer << 0x10) > 0) {
            if (!(sprite->flags & 0x8000)) {
                if (global_state->unk_10 == 0) {
                    return;
                }
            }
        }
        sprite->frameTable = familiar_summon_frames;
        direction_anim = familiar_summon_frames + (((s32) (g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100) >> 9) & 7);
        set_sprite_animation_frame(sprite, *direction_anim, 0, 1);
        action->actor.action_phase = (u8) (action->actor.action_phase + 1);
        return;
    case 9:
        if (!(sprite->flags & 0xE000)) {
            return;
        }
        sprite->frameTable = familiar_save_restore_frames;
        set_sprite_animation_frame(sprite, familiar_save_restore_frames[((s32) (g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100) >> 9) & 7], 0, 1);
        sprite->flags = sprite->flags | 0x200;
        create_familiar_deployment_effect_with_owner_state(action, position, sprite);
        create_familiar_deployment_overlay(action, position, sprite);
        save_slot = find_free_familiar_record_slot();
        item_entry = GAME_STATE->item_list[actor->unk_8A];
        item_entry->kind = 0x13;
        species = (u8) action->saved_summoning_item->unk_00;
        item_entry->unk_03 = save_slot;
        item_entry->amount = 0;
        item_entry->unk_00 = species;
        familiar_record_slots[save_slot] = save_data = (save_slot * 0x8C) + familiar_record_storage;
        *(CreatureSave *)save_data = *(CreatureSave *)actor->target;
        stored_creature = actor->target;
        stored_creature->unk_1C = (s32) (stored_creature->unk_1C | 0x400000);
        hidden_creature = actor->target;
        hidden_creature->unk_14 = (s32) (hidden_creature->unk_14 & 0xFFEFFFFF);
        play_sound_if_enabled(0x704);
        action->actor.action_phase = (u8) (action->actor.action_phase + 1);
        return;
    case 10:
        finished_creature = actor->target;
        finished_actor = actor->target;
        if (!(finished_actor->flags1C & 0x800000)) {
            return;
        }
        unlink_entity_node(finished_creature);
        item_entry = GAME_STATE->item_list[actor->unk_8A];
        saved_creature = familiar_record_slots[item_entry->unk_03 & 0x1F];
        saved_creature->unk_14 = (s32) (saved_creature->unk_14 & ~0x4000);
        release_value = actor->target;
        release_value[-1].unk_00 =
            (u16) (release_value[-1].unk_00 | 0x8000);
        D_800814A0 |= OBJECT_REMOVE_PENDING;
        sprite->frameTable = familiar_save_frames;
        direction_anim = familiar_save_frames + (((s32) (g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100) >> 9) & 7);
        set_sprite_animation_frame(sprite, *direction_anim, 0, 1);
read_next_state:
        action->actor.action_phase = (u8) (action->actor.action_phase + 1);
        return;
    case 11:
        final_flags = sprite->flags;
        if (!(final_flags & 0xE000)) {
            return;
        }
        sprite->flags = final_flags & 0xFDFF;
        action->actor.unk_8C.address = handle_player_input;
        return;
    default:
        return;
    }
}
