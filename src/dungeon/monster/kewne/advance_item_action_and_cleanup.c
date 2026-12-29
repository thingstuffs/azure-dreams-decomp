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
    KEWNE_SPELL_WAIT_CUE = 2, /* never reached: wait for the length of the cue, then set the next one */
    KEWNE_SPELL_WAIT_CD = 3, /* wait until the CD queue is empty */
    KEWNE_SPELL_FINISH = 4, /* let the spell go at frame 4; when the frames end or off screen, end the pose, and give
                             * control back once no actor is active */
};

/* Casts the spell of Kewne's chosen ability, alone or combined, and when the cast ends advances status timers, uses
 * up the turn and hands back to Kewne's behavior. */
void update_kewne_spell_cast(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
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
    void *scanned_actor;
    void *direction_frames;
    ActorRecord *target;
    u8 *facing_frames;

    phase = body->action_phase;
    combined_cast = 0;
    if ((u32)phase > KEWNE_SPELL_FINISH) {
        return;
    }
    switch (phase) {
    case KEWNE_SPELL_CAST:
        switch (actor->creature.action_flags & ACTOR_ACTION_CODE_MASK) {
        case TURN_ACTION_COMBINED_3:
            combined_cast = 1;
            /* fallthrough */
        case TURN_ACTION_ABILITY_3:
            ability = &actor->creature.abilities[2];
            break;
        case TURN_ACTION_COMBINED_2:
            combined_cast = 1;
            /* fallthrough */
        case TURN_ACTION_ABILITY_2:
            ability = &actor->creature.abilities[1];
            break;
        case TURN_ACTION_COMBINED_1:
            combined_cast = 1;
            /* fallthrough */
        case TURN_ACTION_ABILITY_1:
            ability = &actor->creature.abilities[0];
            break;
        default:
            ability = 0;
            break;
        }
        action_state_flags = body->action_state_flags;
        is_combined = combined_cast;
        body->action_state_flags = action_state_flags & ~ACTION_SPELL_RELEASED;
        spell_and_flag = ability->id;
        if (is_combined != 0) {
            spell_and_flag |= 0x80;
        }
        kewne_spell_id_and_combined_flag = spell_and_flag;
        if (is_combined != 0) {
            target = primary_actor_record;
            actor->creature.target = target;
            target_sprite = NODE_HEADER(target)->sprite;
            actor->creature.target_tile_x = target_sprite->tile_x;
            actor->creature.target_tile_y = target_sprite->tile_y;
        } else if (spell_definitions[ability->id].aim == SPELL_AIM_TARGET) {
            target = actor->creature.target;
            if (target != 0) {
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

        if (create_actor_spell_effect(actor, ability, combined_cast, &body->action_state_flags) == 0) {
            return;
        }
        if (combined_cast != 0) {
            kewne_combined_spell_id = ability->id;
            actor->creature.species |= 0x80;
        }
        direction = VIEW_DIRECTION(actor->creature.facing);
        facing_frames = sprite->frameTable;
        select_sprite_entry(sprite, facing_frames[direction], 2);
        sprite->flags |= SPRITE_ANIM_PAUSED;
        /* Never true: the mark 0x80 was set just above. So the CD cue for a spell of two casters is never played. */
        if (combined_cast != 0 && !(actor->creature.species & 0x80)) {
            create_linked_source_object(actor);
            create_linked_child_object(actor);
            body->action_phase++;
        } else {
            actor->creature.species &= 0x7F;
            kewne_spell_id_and_combined_flag &= 0xFF7F;
            create_actor_linked_effect(actor);
            body->action_phase++;
        }
    /* fallthrough */
    case KEWNE_SPELL_PLAY_CUE:
        if (kewne_spell_id_and_combined_flag & 0x80) {
            s32 slot;

            if (get_cd_command_queue_depth() != 0) {
                return;
            }
            play_sound_if_enabled(AUDIO_PLAY_CD_CUE);

            slot = get_weapon_spell_id(kewne_spell_id_and_combined_flag & 0x7F);
            body->action_timer = kewne_spell_duration_table[slot] - 0x10;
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
        spell_id = kewne_spell_id_and_combined_flag & 0x7F;
        audio_base = alternate_spell_audio_cues;
        audio_index = get_weapon_spell_id(spell_id);
        stop_cd_command = 0x1300;
        play_sound_if_enabled(stop_cd_command);
        sound_set_cd_cue_parameters(0, cd_cue_base,
                      (audio_base + ((audio_index << 17) >> 16))[0],
                      (audio_base + ((audio_index << 17) >> 16))[1]);
        Control_CD(CdlSeekL, (void *)get_stream_cue_seek_sector(), 0);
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

        if (!((sprite->frame_index == 4 && (sprite->flags & SPRITE_ANIM_STEPPED)) ||
              (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)))) {
            return;
        }
        body->action_state_flags |= ACTION_SPELL_RELEASED;
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
        direction_frames = kewne_direction_frames;
        if (sprite->frameTable != direction_frames) {
            sprite->frameTable = direction_frames;
            direction = VIEW_DIRECTION(actor->creature.facing);
            select_sprite_entry(sprite, kewne_direction_frames[direction], 0);
        }
        if (g_dungeon_status.active_actor != 0) {
            return;
        }
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        body->action_callback.handler = dispatch_kewne_actions;
        advance_status_timers(actor);
        actor->creature.pending_turn_updates--;
        actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        body->action_state_flags &= 0xFFBF;
        actor->creature.target_tile_x = actor->creature.target_tile_y = 0;
        play_sound_if_enabled(AUDIO_FADE_CD_FAST);
    }
}
