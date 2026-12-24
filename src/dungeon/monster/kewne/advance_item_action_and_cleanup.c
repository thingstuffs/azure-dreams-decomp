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
    KEWNE_SPELL_FINISH = 4, /* let the spell go at frame 4; when it has ended, end the pose and give control back */
};

/* Advance an item action through targeting, audio playback, and animation cleanup. */
/* Starts Kewne's targeted spell and linked effects, times optional CD audio playback, then restores
 * movement and status. */
void advance_item_action_and_cleanup(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor) {
    SpriteFrameState *target_sprite;
    s32 state;
    s32 action_value;
    u8 has_item;
    s16 sound_id;
    u8 *item_addr;
    s32 item_or_audio_base;
    s32 item_id;
    s32 *audio_base;
    s32 direction;
    s32 cd_param;
    s32 audio_index;
    void *resource;
    ActorRecord *target;
    u8 *facing_frames;

    state = body->action_phase;
    item_or_audio_base = 0;
    if ((u32)state > KEWNE_SPELL_FINISH) {
        return;
    }
    switch (state) {
    case KEWNE_SPELL_CAST:
        switch (actor->action_flags & ACTOR_ACTION_CODE_MASK) {
        case TURN_ACTION_COMBINED_3:
            item_or_audio_base = 1;
            /* fallthrough */
        case TURN_ACTION_ABILITY_3:
            item_addr = &actor->abilities[2].id;
            break;
        case TURN_ACTION_COMBINED_2:
            item_or_audio_base = 1;
            /* fallthrough */
        case TURN_ACTION_ABILITY_2:
            item_addr = &actor->abilities[1].id;
            break;
        case TURN_ACTION_COMBINED_1:
            item_or_audio_base = 1;
            /* fallthrough */
        case TURN_ACTION_ABILITY_1:
            item_addr = &actor->abilities[0].id;
            break;
        default:
            item_addr = 0;
            break;
        }
        action_value = body->action_state_flags;
        has_item = item_or_audio_base;
        body->action_state_flags = action_value & ~ACTION_SPELL_RELEASED;
        state = *item_addr;
        if (has_item != 0) {
            state |= 0x80;
        }
        kewne_item_action_choice = state;
        if (has_item != 0) {
            target = primary_actor_record;
            actor->target = target;
            target_sprite = NODE_HEADER(target)->sprite;
            actor->target_tile_x = target_sprite->tile_x;
            actor->target_tile_y = target_sprite->tile_y;
        } else if (item_action_definitions[*item_addr].kind == SPELL_AIM_TARGET) {
            target = actor->target;
            if (target != 0) {
                target_sprite = NODE_HEADER(target)->sprite;
                actor->target_tile_x = target_sprite->tile_x;
                actor->target_tile_y = target_sprite->tile_y;
            }
        } else {
            resource = scan_actor_along_heading(actor, sprite->tile_x,
                                sprite->tile_y, actor->facing, SPELL_CAST_SCAN_TILES);
            actor->target = resource;
            actor->target_tile_x = abs(actor->target_tile_x);
            actor->target_tile_y = abs(actor->target_tile_y);
        }

        if (create_actor_spell_effect(actor, item_addr, item_or_audio_base, &body->action_state_flags) == 0) {
            return;
        }
        if (item_or_audio_base != 0) {
            kewne_effect_item_id = *item_addr;
            actor->species |= 0x80;
        }
        direction = VIEW_DIRECTION(actor->facing);
        facing_frames = sprite->frameTable;
        select_sprite_entry(sprite, facing_frames[direction], 2);
        sprite->flags |= SPRITE_ANIM_PAUSED;
        /* Never true: the mark 0x80 was set just above. So the CD cue for a spell of two casters is never played. */
        if (item_or_audio_base != 0 && !(actor->species & 0x80)) {
            create_linked_source_object(actor);
            create_linked_child_object(actor);
            body->action_phase++;
        } else {
            actor->species &= 0x7F;
            kewne_item_action_choice &= 0xFF7F;
            create_actor_linked_effect(actor);
            body->action_phase++;
        }
    /* fallthrough */
    case KEWNE_SPELL_PLAY_CUE:
        if (kewne_item_action_choice & 0x80) {
            s32 slot;

            if (get_cd_command_queue_depth() != 0) {
                return;
            }
            play_sound_if_enabled(AUDIO_PLAY_CD_CUE);

            slot = resolve_alternate_spell_id(kewne_item_action_choice & 0x7F);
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
        item_id = kewne_item_action_choice & 0x7F;
        audio_base = alternate_spell_audio_cues;
        audio_index = resolve_alternate_spell_id(item_id);
        sound_id = 0x1300;
        play_sound_if_enabled(sound_id);
        sound_set_cd_cue_parameters(0, cd_cue_base,
                      (audio_base + ((audio_index << 17) >> 16))[0],
                      (audio_base + ((audio_index << 17) >> 16))[1]);
        cd_param = read_stream_cue_start_offset();
        Control_CD(CdlSeekL, cd_param, 0);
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
        resource = kewne_direction_frames;
        if (sprite->frameTable != resource) {
            sprite->frameTable = resource;
            direction = VIEW_DIRECTION(actor->facing);
            select_sprite_entry(sprite, kewne_direction_frames[direction], 0);
        }
        if (g_dungeon_status.active_actor != 0) {
            return;
        }
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        body->action_callback.handler = update_actor_animation_and_behavior;
        advance_status_timers(actor);
        actor->pending_turn_updates--;
        actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        body->action_state_flags &= 0xFFBF;
        actor->target_tile_x = actor->target_tile_y = 0;
        play_sound_if_enabled(AUDIO_FADE_CD_FAST);
    }
}
