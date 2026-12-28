#include "shared/game_state.h"
#include "dungeon/actor/actor_page.h"
#include "dungeon/player.h"
#include "shared/actor_property_flags.h"
#include "common.h"
#include "dungeon/item/actor_target.h"
#include "shared/record_ptrs.h"
#include "shared/entity.h"
#include "dungeon/item.h"
#include "dungeon/actor/effect.h"
#include "dungeon/actor.h"
#include "shared/dungeon_floor.h"

/* Applies a bark: Bark Proof blocks it, a familiar not told to stand changes to its next AI mode, others may be
 * paralyzed. */
u32 apply_bark_to_actor(ActorRecord *actor, s16 action_arg_1, s16 action_arg_2)
{
    s16 effect_result;
    s32 status_mask;
    s32 slot;
    ActorRecord *message_target;
    const u8 *message;
    ActorRecord *linked_object;
    s32 state_index;
    s32 state_offset;
    GameState *table_page;

    slot = 1;
    if (actor->creature.property_flags & ACTOR_PARTY_MEMBER) {

        status_mask = TALENT_BARK_PROOF;
        do {
            linked_object = dungeon_player_actor->tail.player.familiars[slot];
            if ((linked_object != 0) && (linked_object->creature.talent_flags & status_mask)) {
                message_target = actor;
                message = status_flag_blocked_action_message;
                display_message_after_actor_name(message_target, message);
                return 0;
            }
            slot--;
        } while (slot >= 0);
    } else if (actor->creature.talent_flags & TALENT_BARK_PROOF) {
        message_target = actor;
        message = status_flag_blocked_action_message;
        display_message_after_actor_name(message_target, message);
        return 0;
    }

    if (actor->creature.property_flags & ACTOR_PARTY_MEMBER) {
        state_index = actor->creature.ai_mode;
        if ((state_index != FAMILIAR_STANDS) && (actor->creature.species != 0)) {
            actor->creature.ai_mode = state_index + 1;
            state_index = find_player_familiar_slot(actor);
            if (state_index >= 0) {
                table_page = GAME_STATE;
                state_offset = state_index * 2;
                table_page->familiar_ai_mode[state_index] = actor->creature.ai_mode;
            }
            display_message_after_actor_name(actor, familiar_ai_mode_advanced_message);
            return 1;
        }
        try_apply_paralysis_effect(actor, action_arg_1, action_arg_2);
        return 1;
    }

    effect_result = try_apply_paralysis_effect(actor, action_arg_1, action_arg_2);
    return (u32)~effect_result >> 31;
}
