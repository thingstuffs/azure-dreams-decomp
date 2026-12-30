#include "engine/graphics/select_sprite_entry_api.h"
#include "dungeon/effect/screen.h"
#include "shared/audio_commands.h"
#include "shared/actor_status_flags.h"
#include "common.h"
#include "shared/object_node.h"
#include "shared/def_table.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "engine/cd.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/actor/status.h"
#include "dungeon/player/object.h"
#include "dungeon/item.h"
#include "dungeon/actor.h"
#include "dungeon/monster/manoeva.h"
#include "sdk/libc.h"
#include "dungeon/system.h"
#include "dungeon/monster/manoeva/direction_frames.h"
#include "shared/actor_action_flags.h"
#include "dungeon/actor/state_ids.h"
#include "shared/spell_ids.h"

typedef __SIZE_TYPE__ uptr;

/* Select Manoeva's spell and target and play the charge and release animations. Recenter Manoeva and resume normal
 * actions afterward. */
void update_manoeva_spell_cast(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                               ActorRecord *actor) {
    u8 state;
    s32 combined_cast;
    s32 action_code;
    SpriteFrameState *target_sprite;
    DungeonGlobalStatus *dungeon_status;

    state = body->action_phase;
    combined_cast = SPELL_CAST_NORMAL;
    switch (state) {
    case ACTOR_CHARGED_SPELL_CAST: {
        s16 target_primary;
        ActorRecord *target;
        ActorAbility *ability;

        ability = NULL;
        if (actor->creature.state_flags & ACTOR_PLAYER_SIDE) {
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
                break;
            }
        } else {
            action_code = actor->creature.action_flags & ACTOR_ACTION_CODE_MASK;
            switch (action_code) {
            case TURN_ACTION_ABILITY_3:
                ability = &actor->creature.abilities[2];
                break;
            case TURN_ACTION_ABILITY_2:
                ability = &actor->creature.abilities[1];
                break;
            case TURN_ACTION_ABILITY_1:
                ability = &actor->creature.abilities[0];
                break;
            default:
                break;
            }
        }
        if (ability->id == SPELL_NONE) {
            return;
        }

        body->action_state_flags &= ~ACTION_SPELL_RELEASED;
        target_primary = combined_cast;
        if (target_primary) {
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
            actor->creature.target =
                scan_actor_along_heading(actor,
                                         sprite->tile_x,
                                         sprite->tile_y,
                                         actor->creature.facing,
                                         SPELL_CAST_SCAN_TILES);
            actor->creature.target_tile_x = abs(actor->creature.target_tile_x);
            actor->creature.target_tile_y = abs(actor->creature.target_tile_y);
        }

        if (!create_actor_spell_effect(actor, ability, combined_cast, &body->action_state_flags)) {
            return;
        }
        create_actor_linked_effect(actor);
        body->action_phase++;
        return;
    }

    case ACTOR_CHARGED_SPELL_WAIT_CD:
        if (get_cd_command_queue_depth()) {
            sprite->flags |= SPRITE_ANIM_PAUSED;
            return;
        }
        sprite->flags &= ~SPRITE_ANIM_PAUSED;
        body->action_phase++;

    /* fallthrough */
    case ACTOR_CHARGED_SPELL_CHARGE:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        SELECT_VIEW_FRAMES(sprite, manoeva_spell_release_direction_frames, actor->creature.facing);
        body->action_phase++;
        return;

    case ACTOR_CHARGED_SPELL_RELEASE:
        if (sprite->frame_index == 6 && (sprite->flags & SPRITE_ANIM_STEPPED)) {
            body->action_state_flags |= ACTION_SPELL_RELEASED;
        } else if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            body->action_state_flags |= ACTION_SPELL_RELEASED;
        }
        if (!(body->action_state_flags & ACTION_SPELL_RELEASED)) {
            return;
        }
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }

        SELECT_VIEW_FRAMES(sprite, manoeva_action_finish_direction_frames, actor->creature.facing);
        body->action_phase++;
        return;

    case ACTOR_CHARGED_SPELL_FINISH:
        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            SELECT_VIEW_FRAMES(sprite, manoeva_direction_frames, actor->creature.facing);
        }
        position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
        dungeon_status = &g_dungeon_status;
        if (dungeon_status->active_actor != NULL) {
            return;
        }
        dungeon_status->activity_counts.parts.pending_action_count--;
        body->action_callback.handler = update_manoeva_turn;
        advance_status_timers(actor);
        actor->creature.target_tile_x = actor->creature.target_tile_y = 0;
        actor->creature.pending_turn_updates--;
        actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        play_sound_if_enabled(AUDIO_FADE_CD_FAST);
        return;
    default:
        return;
    }
}
