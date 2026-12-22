#include "engine/graphics/select_sprite_entry_api.h"
#include "dungeon/effect/screen.h"
#include "shared/audio_commands.h"
#include "shared/actor_status_flags.h"
#include "common.h"
#include "sdk/libc.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "shared/def_table.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "records/Rec_D_80082E80.h"
#include "shared/entity.h"
#include "engine/cd.h"
#include "dungeon/actor/status.h"
#include "dungeon/player/object.h"
#include "dungeon/item.h"
#include "dungeon/actor.h"
#include "dungeon/monster/nyuel.h"
#include "dungeon/system.h"
#include "dungeon/data.h"
#include "shared/actor_action_flags.h"
#include "dungeon/actor/state_ids.h"



/* Runs the actor's selected item action and handles its wait and completion phases. */
/* Starts a targeted Nyuel spell and linked effect, waits for loading and casting animation, then restores
 * idle and status. */
void run_selected_item_action(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor)
{
    s32 is_special;
    u8 *item_slot;
    ActorRecord *target;
    DungeonGlobalStatus *scratch_pointer;
    SpriteFrameState *target_sprite;

    is_special = 0;

    switch (body->action_phase) {
    case ACTOR_SPELL_CAST:
        if (actor->flags1C & ACTOR_PLAYER_SIDE) {
            u32 kind_index;

            kind_index = actor->action_flags & ACTOR_ACTION_CODE_MASK;
            switch (kind_index) {
            case TURN_ACTION_COMBINED_3:
                is_special = 1;
            /* fallthrough */
            case TURN_ACTION_ABILITY_3:
                item_slot = &actor->abilities[2].id;
                break;
            case TURN_ACTION_COMBINED_2:
                is_special = 1;
                /* fall through */
            case TURN_ACTION_ABILITY_2:
                item_slot = &actor->abilities[1].id;
                break;
            case TURN_ACTION_COMBINED_1:
                is_special = 1;
                /* fall through */
            case TURN_ACTION_ABILITY_1:
                item_slot = &actor->abilities[0].id;
                break;
            default:
                item_slot = 0;
                break;
            }
        } else {
            s32 item_kind;

            item_kind = actor->action_flags & ACTOR_ACTION_CODE_MASK;
            switch (item_kind) {
            case TURN_ACTION_ABILITY_3:
                item_slot = &actor->abilities[2].id;
                break;
            case TURN_ACTION_ABILITY_2:
                item_slot = &actor->abilities[1].id;
                break;
            case TURN_ACTION_ABILITY_1:
                item_slot = &actor->abilities[0].id;
                break;
            default:
                item_slot = 0;
                break;
            }
        }
        if (*item_slot != 0) {
            s16 use_special;

            body->action_state_flags &= 0xFF7F;

            use_special = is_special;
            if (use_special != 0) {
                target = primary_actor_record;
                actor->target = target;
                target_sprite = NODE_HEADER(target)->sprite;
                actor->target_tile_x = target_sprite->tile_x;
                actor->target_tile_y = target_sprite->tile_y;
            } else {
                u8 item_id;

                item_id = *item_slot;
                if (item_action_definitions[item_id].kind == SPELL_AIM_TARGET) {
                    target = actor->target;
                    if (target != 0) {
                        target_sprite = NODE_HEADER(target)->sprite;
                        actor->target_tile_x = target_sprite->tile_x;
                        actor->target_tile_y = target_sprite->tile_y;

                    }
                } else {
                    s32 dx;
                    s32 dy;

                    actor->target = scan_actor_along_heading(
                        actor, sprite->tile_x, sprite->tile_y,
                        actor->facing, 0x10);
                    dx = abs(actor->target_tile_x);
                    dy = abs(actor->target_tile_y);
                    actor->target_tile_x = dx;
                    actor->target_tile_y = dy;
                }
            }


            if (create_actor_spell_effect(actor, item_slot, is_special,
                &body->action_state_flags) == 0) {
                return;
            }
            create_actor_linked_effect(actor);
            body->action_phase++;
            return;

        }
        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
        g_dungeon_status.active_actor = 0;
        primary_actor_record->action_data.halves.high--;
        advance_status_timers(actor);
        actor->pending_turn_updates--;
        body->action_callback.handler = nyuel_action_resume_address;
        actor->target_tile_x = actor->target_tile_y = 0;
        actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        return;

    case ACTOR_SPELL_WAIT_CD:
        if (get_cd_command_queue_depth()) {
            sprite->flags |= SPRITE_ANIM_PAUSED;
            return;
        }
        sprite->flags &= ~SPRITE_ANIM_PAUSED;
        body->action_phase++;

    /* fallthrough */
    case ACTOR_SPELL_FINISH:
        if ((sprite->frame_index == 3 &&
            (sprite->flags & SPRITE_ANIM_STEPPED)) ||
            (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            sprite->flags |= SPRITE_ANIM_PAUSED;
            body->action_timer = 1;
            body->action_state_flags |= 0x80;
        }

        body->action_timer--;
        if ((s16)body->action_timer <= 0) {
            body->action_timer = 0;
            sprite->flags &= ~SPRITE_ANIM_PAUSED;
        }
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
        if (sprite->frameTable != nyuel_frame_set_2) {
            u8 *direction_frames;

            direction_frames = nyuel_frame_set_2;
            sprite->frameTable = direction_frames;
            select_sprite_entry(sprite, direction_frames[VIEW_DIRECTION(actor->facing)], 0);
        }
        scratch_pointer = &g_dungeon_status;
        if (scratch_pointer->active_actor != 0) {
            return;
        }
        scratch_pointer->activity_counts.parts.pending_action_count--;
        body->action_callback.handler = nyuel_action_resume_address;
        advance_status_timers(actor);
        actor->target_tile_x = actor->target_tile_y = 0;
        actor->pending_turn_updates--;
        actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        play_sound_if_enabled(AUDIO_FADE_CD_FAST);

        return;
    default:
        return;
    }
}
