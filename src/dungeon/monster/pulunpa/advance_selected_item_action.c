#include "engine/graphics/select_sprite_entry_api.h"
#include "dungeon/effect/screen.h"
#include "shared/audio_commands.h"
#include "shared/actor_status_flags.h"
#include "common.h"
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
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/monster/pulunpa.h"
#include "sdk/libc.h"
#include "dungeon/system.h"
#include "dungeon/data.h"
#include "shared/actor_action_flags.h"
#include "dungeon/actor/state_ids.h"



/* Advances the selected item action and resets movement when it ends. */
void advance_selected_item_action(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor)
{
    s32 special;
    u8 *selection;
    ActorRecord *active;
    SpriteFrameState *target_sprite;
    DungeonGlobalStatus *scratch_pointer;

    special = 0;

    switch (body->action_phase) {
    case ACTOR_SPELL_CAST:
        if (actor->flags1C & ACTOR_PLAYER_SIDE) {
            switch (actor->action_flags & ACTOR_ACTION_CODE_MASK) {
            case TURN_ACTION_COMBINED_3:
                special = 1;
                /* fallthrough */
            case TURN_ACTION_ABILITY_3:
                selection = &actor->abilities[2].id;
                break;
            case TURN_ACTION_COMBINED_2:
                special = 1;
                /* fallthrough */
            case TURN_ACTION_ABILITY_2:
                selection = &actor->abilities[1].id;
                break;
            case TURN_ACTION_COMBINED_1:
                special = 1;
                /* fallthrough */
            case TURN_ACTION_ABILITY_1:
                selection = &actor->abilities[0].id;
                break;
            default:
                selection = 0;
                break;
            }
        } else {
            switch (actor->action_flags & ACTOR_ACTION_CODE_MASK) {
            case TURN_ACTION_ABILITY_3:
                selection = &actor->abilities[2].id;
                break;
            case TURN_ACTION_ABILITY_2:
                selection = &actor->abilities[1].id;
                break;
            case TURN_ACTION_ABILITY_1:
                selection = &actor->abilities[0].id;
                break;
            default:
                selection = 0;
                break;
            }
        }

        if (*selection != 0) {
            s16 special_test;

            body->action_state_flags &= 0xFF7F;

            special_test = special;
            if (special_test != 0) {
                active = primary_actor_record;
                actor->target = active;
                target_sprite = NODE_HEADER(active)->sprite;
                actor->target_tile_x = target_sprite->tile_x;
                actor->target_tile_y = target_sprite->tile_y;
            } else {
                u8 item_id;

                item_id = *selection;
                if (item_action_definitions[item_id].kind == SPELL_AIM_TARGET) {
                    active = actor->target;
                    if (active != 0) {
                        target_sprite = NODE_HEADER(active)->sprite;
                        actor->target_tile_x = target_sprite->tile_x;
                        actor->target_tile_y = target_sprite->tile_y;
                    }
                } else {



                    actor->target = scan_actor_along_heading(
                        actor, sprite->tile_x, sprite->tile_y,
                        actor->facing, 0x10);
                    actor->target_tile_x = abs(actor->target_tile_x);
                    actor->target_tile_y = abs(actor->target_tile_y);
                }
            }

            if (create_actor_spell_effect(actor, selection, special,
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
            body->action_callback.handler = pulunpa_action_resume_address;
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
        if ((sprite->frame_index == 7 &&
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
        if (sprite->frameTable != pulunpa_frame_set_1) {
            u8 *anim_table;

            anim_table = pulunpa_frame_set_1;
            sprite->frameTable = anim_table;
            select_sprite_entry(sprite, anim_table[VIEW_DIRECTION(actor->facing)], 0);
        }
        scratch_pointer = &g_dungeon_status;
        if (scratch_pointer->active_actor != 0) {
            return;
        }
        scratch_pointer->activity_counts.parts.pending_action_count--;
        body->action_callback.handler = pulunpa_action_resume_address;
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
