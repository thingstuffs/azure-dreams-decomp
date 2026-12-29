#include "shared/actor_status_flags.h"
#include "shared/object_node.h"
#include "shared/record_ptrs.h"
#include "common.h"
#include "dungeon/monster/killer.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "dungeon/actor/status.h"
#include "engine/graphics.h"
#include "dungeon/actor.h"
#include "dungeon/effect/screen.h"
#include "dungeon/item.h"
#include "dungeon/item/message.h"
#include "dungeon/system.h"



#include "dungeon/actor/spend_actor_mp_api.h"

#include "shared/dungeon_floor.h"
#include "shared/actor_action_flags.h"
#include "dungeon/actor/state_ids.h"

/* Killer shows a message, leaps and strikes the actor ahead, then spends 16 MP and gets its old luck and anger back.
 * The begin routine raised the luck to 0xFF. */
void update_killer_get_serious(ActorRecord *body, ObjectPosition *motion_data, SpriteFrameState *sprite, ActorRecord *entity_data)
{
    u8 *message_start;
    s32 velocity_z;
    s32 index;

    switch (body->action_phase) {
    case ACTOR_STAGED_ATTACK_WIND_UP:
        message_start = get_unused_text_buffer();
        if ((entity_data->creature.facing >> DIRECTION_SHIFT) & DIRECTION_DIAGONAL_BIT) {
            clear_byte_and_advance(expand_text_control_codes(
                dungeon_killer_psyched_up_tail_message, append_entity_display_text(entity_data, message_start)));
        } else {
            clear_byte_and_advance(expand_text_control_codes(
                dungeon_killer_true_power_tail_message, append_entity_display_text(entity_data, message_start)));
        }
        display_text_with_fullwidth_adjustment(message_start);

        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_phase = ACTOR_STAGED_ATTACK_FINISH;
            body->action_timer = 0;
            sprite->flags |= SPRITE_ANIM_DONE;
            resolve_attack_damage_and_effects(entity_data, sprite, entity_data->creature.facing, ATTACK_ADJACENT_TILE);
            break;
        }
        sprite->frameTable = killer_get_serious_leap_direction_frames;
        index = (g_game_work.view.camera_rotation.parts.viewAngle + entity_data->creature.facing + ANGLE_STEP / 2) >> DIRECTION_SHIFT;
        select_sprite_entry(sprite, killer_get_serious_leap_direction_frames[index & DIRECTION_MASK], 0);
        body->height_offset.value = 0;
        body->action_state_flags |= ACTION_NO_GRAVITY;
        motion_data->velocity_z.v = WORLD_UNITS(-16);
        body->action_phase++;
        break;
    case ACTOR_STAGED_ATTACK_START:
        velocity_z = motion_data->velocity_z.v + 0x20000;
        motion_data->velocity_z.v = velocity_z;
        body->height_offset.value += velocity_z;
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            break;
        }
        sprite->frameTable = killer_get_serious_strike_direction_frames;
        index = (g_game_work.view.camera_rotation.parts.viewAngle + entity_data->creature.facing + ANGLE_STEP / 2) >> DIRECTION_SHIFT;
        select_sprite_entry(sprite, killer_get_serious_strike_direction_frames[index & DIRECTION_MASK], 0);
        body->action_timer = 8;
        body->action_state_flags &= ~ACTION_NO_GRAVITY;
        body->action_phase++;
        break;
    case ACTOR_STAGED_ATTACK_STRIKE:
        body->action_timer--;
        if ((body->action_timer == 0) || (sprite->flags & SPRITE_OFFSCREEN)) {
            resolve_attack_damage_and_effects(entity_data, sprite, entity_data->creature.facing, ATTACK_ADJACENT_TILE);
        }
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            break;
        }
        sprite->frameTable = killer_get_serious_recover_direction_frames;
        index = (g_game_work.view.camera_rotation.parts.viewAngle + entity_data->creature.facing + ANGLE_STEP / 2) >> DIRECTION_SHIFT;
        select_sprite_entry(sprite, killer_get_serious_recover_direction_frames[index & DIRECTION_MASK], 0);

        body->action_phase++;
        break;
    case ACTOR_STAGED_ATTACK_FINISH:
        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            motion_data->velocity_x.v = motion_data->velocity_y.v = 0;
            spend_actor_mp(entity_data, MP_POINTS(16));
            body->action_callback.handler = update_killer_behavior;
            g_dungeon_status.active_actor = 0;
            advance_status_timers(entity_data);

            if (body->action_state_flags & KILLER_WAS_ANGRY) {
                entity_data->creature.state_flags |= ACTOR_ANGRY;
            } else {
                entity_data->creature.state_flags &= ~ACTOR_ANGRY;
            }
            entity_data->creature.luck = body->tail.scratch.killer.saved_luck;
            if (entity_data->creature.pending_turn_updates == 0) {
                entity_data->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
            } else {
                actor_update_node_cursor = NODE_HEADER(entity_data);
            }
        }
        break;
    }
}
