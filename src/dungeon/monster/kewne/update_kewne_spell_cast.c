#include "dungeon/effect/screen.h"
#include "shared/sound_state.h"
#include "sdk/libc.h"
#include "shared/audio_commands.h"
#include "common.h"
#include "dungeon/monster/kewne.h"
#include "shared/object_node.h"
#include "shared/def_table.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "engine/cd.h"
#include "shared/sprite_frame_state.h"
#include "engine/graphics.h"
#include "dungeon/player/object.h"
#include "dungeon/system.h"
#include "dungeon/actor/status.h"
#include "dungeon/item/actor_target.h"
#include "dungeon/item.h"
#include "dungeon/actor.h"
#include "slus.h"
#include "slus/animation_tick_data.h"
#include "dungeon/data.h"
#include "shared/dungeon_floor.h"
#include "shared/actor_action_flags.h"
#include "engine/cd_commands.h"

/* ActorRecord.action_phase of ACTOR_STATE_SPELL. */
enum KewneSpellPhase {
    KEWNE_SPELL_CAST = 0, /* start the spell */
    KEWNE_SPELL_PLAY_CUE = 1, /* go on to WAIT_CD; the CD cue for a spell of two casters is never played, see below */
    /* Unreachable. Wait out the cue timer, initialized to the table duration minus 16, then prepare the next cue. */
    KEWNE_SPELL_WAIT_CUE = 2,
    KEWNE_SPELL_WAIT_CD = 3, /* wait until the CD queue is empty */
    KEWNE_SPELL_FINISH = 4, /* let the spell go at frame 4; when the frames end or off screen, end the pose, and give
                             * control back once no actor is active */
};

/* The sprite frame that cues spell release for Kewne. */
enum KewneSpellFrame {
    KEWNE_SPELL_PAUSE_FRAME = 2, /* Start the casting pose here and pause it while the effect is prepared */
    KEWNE_SPELL_RELEASE_FRAME = 4, /* Release the spell before waiting for the pose to finish */
};

/* Temporary combined spell mark in the species byte during Kewne casting. */
enum KewneSpeciesMark {
    KEWNE_SPECIES_CLEAR_MARK = 0x7F, /* Keep the species ID while removing the combined cast mark */
    KEWNE_SPECIES_COMBINED_MARK = 0x80, /* A marked cast uses the single linked effect and clears the mark. */
};

/* Bit fields of kewne_spell_id_and_combined_flag, the saved spell choice. */
enum KewneSpellChoice {
    KEWNE_CHOICE_ID_MASK = 0x7F, /* Extract the spell ID for the weapon spell lookup */
    KEWNE_CHOICE_COMBINED = 0x80, /* Marks a combined spell in the saved spell number */
    KEWNE_CHOICE_CLEAR_COMBINED = 0xFF7F, /* Clear the combined flag in the saved halfword before the cue check */
};

/* Casts the spell of Kewne's chosen ability, alone or combined, and when the cast ends advances status timers, uses
 * up the turn and hands back to Kewne's behavior. */
void update_kewne_spell_cast(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                             ActorRecord *actor) {
    SpriteFrameState *target_sprite;
    s32 phase;
    s32 spell_and_flag;
    s32 action_state_flags;
    u8 is_combined;
    s16 stop_cd_command;
    ActorAbility *ability;
    s32 combined_cast;
    s32 spell_id;
    s32 *audio_base;
    s32 direction;
    s32 audio_index;
    ActorRecord *scanned_actor;
    u8 *direction_frames;
    ActorRecord *target;
    u8 *facing_frames;

    phase = body->action_phase;
    combined_cast = SPELL_CAST_NORMAL;
    if ((u32)phase > KEWNE_SPELL_FINISH) {
        return;
    }
    switch (phase) {
    case KEWNE_SPELL_CAST:
        switch (actor->creature.action_flags & ACTOR_ACTION_CODE_MASK) {
        case TURN_ACTION_COMBINED_3:
            combined_cast = SPELL_CAST_COMBINED;
            /* fallthrough */
        case TURN_ACTION_ABILITY_3:
            ability = &actor->creature.abilities[2];
            break;
        case TURN_ACTION_COMBINED_2:
            combined_cast = SPELL_CAST_COMBINED;
            /* fallthrough */
        case TURN_ACTION_ABILITY_2:
            ability = &actor->creature.abilities[1];
            break;
        case TURN_ACTION_COMBINED_1:
            combined_cast = SPELL_CAST_COMBINED;
            /* fallthrough */
        case TURN_ACTION_ABILITY_1:
            ability = &actor->creature.abilities[0];
            break;
        default:
            ability = NULL;
            break;
        }
        action_state_flags = body->action_state_flags;
        is_combined = combined_cast;
        body->action_state_flags = action_state_flags & ~ACTION_SPELL_RELEASED;
        spell_and_flag = ability->id;
        if (is_combined != SPELL_CAST_NORMAL) {
            spell_and_flag |= KEWNE_CHOICE_COMBINED;
        }
        kewne_spell_id_and_combined_flag = spell_and_flag;
        if (is_combined != SPELL_CAST_NORMAL) {
            target = primary_actor_record;
            actor->creature.target = target;
            target_sprite = NODE_HEADER(target)->sprite;
            actor->creature.target_tile_x = target_sprite->tile_x;
            actor->creature.target_tile_y = target_sprite->tile_y;
        } else if (spell_definitions[ability->id].aim == SPELL_AIM_TARGET) {
            target = actor->creature.target;
            if (target != NULL) {
                target_sprite = NODE_HEADER(target)->sprite;
                actor->creature.target_tile_x = target_sprite->tile_x;
                actor->creature.target_tile_y = target_sprite->tile_y;
            }
        } else {
            scanned_actor = scan_actor_along_heading(actor, sprite->tile_x,
                                                     sprite->tile_y, actor->creature.facing, SPELL_CAST_SCAN_TILES);
            actor->creature.target = scanned_actor;
            actor->creature.target_tile_x = abs(actor->creature.target_tile_x);
            actor->creature.target_tile_y = abs(actor->creature.target_tile_y);
        }

        if (create_actor_spell_effect(actor, ability, combined_cast, &body->action_state_flags) == NULL) {
            return;
        }
        if (combined_cast != 0) {
            kewne_combined_spell_id = ability->id;
            actor->creature.species |= KEWNE_SPECIES_COMBINED_MARK;
        }
        direction = VIEW_DIRECTION(actor->creature.facing);
        facing_frames = sprite->frameTable;
        select_sprite_entry(sprite, facing_frames[direction], KEWNE_SPELL_PAUSE_FRAME);
        sprite->flags |= SPRITE_ANIM_PAUSED;
        /* Never true: the mark 0x80 was set just above. So the CD cue for a spell of two casters is never played. */
        if (combined_cast != 0 && !(actor->creature.species & KEWNE_SPECIES_COMBINED_MARK)) {
            create_kewne_spell_particle_controller(actor);
            create_linked_child_object(actor);
            body->action_phase++;
        } else {
            actor->creature.species &= KEWNE_SPECIES_CLEAR_MARK;
            kewne_spell_id_and_combined_flag &= KEWNE_CHOICE_CLEAR_COMBINED;
            create_actor_linked_effect(actor);
            body->action_phase++;
        }
    /* fallthrough */
    case KEWNE_SPELL_PLAY_CUE:
        if (kewne_spell_id_and_combined_flag & KEWNE_CHOICE_COMBINED) {
            s32 duration_spell_id;

            if (get_cd_command_queue_depth() != 0) {
                return;
            }
            play_sound_if_enabled(AUDIO_PLAY_CD_CUE);

            duration_spell_id = get_weapon_spell_id(kewne_spell_id_and_combined_flag & KEWNE_CHOICE_ID_MASK);
            body->action_timer = kewne_spell_duration_table[duration_spell_id] - 16;
            body->action_phase++;
            return;
        }
        body->action_phase += 2;
        return;

    case KEWNE_SPELL_WAIT_CUE:
        body->action_timer -= animation_tick_scale;
        if (body->action_timer < 3) {
            sprite->flags &= ~SPRITE_ANIM_PAUSED;
        }
        if (body->action_timer > 0) {
            return;
        }
        spell_id = kewne_spell_id_and_combined_flag & KEWNE_CHOICE_ID_MASK;
        audio_base = alternate_spell_audio_cues;
        audio_index = get_weapon_spell_id(spell_id);
        stop_cd_command = AUDIO_STOP_CD_CUE;
        play_sound_if_enabled(stop_cd_command);
        sound_set_cd_cue_parameters(CD_CUE_FULL_LEVEL, cd_cue_base,
                                    (audio_base + ((audio_index << 17) >> 16))[0],
                                    (audio_base + ((audio_index << 17) >> 16))[1]);
        Control_CD(CdlSeekL, (void *)get_stream_cue_seek_sector(), NULL);
        body->action_phase++;

    /* fallthrough */
    case KEWNE_SPELL_WAIT_CD:
        if (get_cd_command_queue_depth() != 0) {
            sprite->flags |= SPRITE_ANIM_PAUSED;
            return;
        }
        sprite->flags &= ~SPRITE_ANIM_PAUSED;
        body->action_phase++;

    /* fallthrough */
    case KEWNE_SPELL_FINISH:
        if (!(body->action_state_flags & ACTION_SPELL_RELEASED)) {
            sprite->frame_ticks--;
        }

        if (!((sprite->frame_index == KEWNE_SPELL_RELEASE_FRAME && (sprite->flags & SPRITE_ANIM_STEPPED)) ||
              (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)))) {
            return;
        }
        body->action_state_flags |= ACTION_SPELL_RELEASED;
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
        direction_frames = kewne_direction_frames;
        if (sprite->frameTable != direction_frames) {
            sprite->frameTable = direction_frames;
            direction = VIEW_DIRECTION(actor->creature.facing);
            select_sprite_entry(sprite, kewne_direction_frames[direction], 0);
        }
        if (g_dungeon_status.active_actor != NULL) {
            return;
        }
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        body->action_callback.handler = update_kewne_turn;
        advance_status_timers(actor);
        actor->creature.pending_turn_updates--;
        actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        body->action_state_flags &= 0xFFBF;
        actor->creature.target_tile_x = actor->creature.target_tile_y = 0;
        play_sound_if_enabled(AUDIO_FADE_CD_FAST);
    }
}
