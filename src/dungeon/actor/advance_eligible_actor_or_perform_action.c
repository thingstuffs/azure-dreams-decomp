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

/* Checks status flags, advances eligible actor state, or performs the requested action. */
u32 advance_eligible_actor_or_perform_action(ActorRecord *actor, s16 action_arg_1, s16 action_arg_2)
{
    s16 effect_result;
    s32 status_mask;
    s32 slot;
    void *message_target;
    u8 *message;
    ActorRecord *linked_object;
    s32 state_index;
    s32 state_offset;
    GameState *table_page;

    slot = 1;
    if (actor->flags14 & ACTOR_PARTY_MEMBER) {

        status_mask = TALENT_BARK_PROOF;
        do {
            linked_object = dungeon_actor_ring_anchor->tail.player.familiars[slot];
            if ((linked_object != 0) && (linked_object->status_flags & status_mask)) {
                message_target = actor;
                message = status_flag_blocked_action_message;
                adjust_source_value_and_finalize(message_target, message);
                return 0;
            }
            slot--;
        } while (slot >= 0);
    } else if (actor->status_flags & TALENT_BARK_PROOF) {
        message_target = actor;
        message = status_flag_blocked_action_message;
        adjust_source_value_and_finalize(message_target, message);
        return 0;
    }

    if (actor->flags14 & ACTOR_PARTY_MEMBER) {
        state_index = actor->ai_mode;
        if ((state_index != FAMILIAR_STANDS) && (actor->species != 0)) {
            actor->ai_mode = state_index + 1;
            state_index = find_linked_object_slot_index(actor);
            if (state_index >= 0) {
                table_page = GAME_STATE;
                state_offset = state_index * 2;
                table_page->familiar_ai_mode[state_index] = actor->ai_mode;
            }
            adjust_source_value_and_finalize(actor, party_stage_advanced_message);
            return 1;
        }
        try_apply_paralysis_effect(actor, action_arg_1, action_arg_2);
        return 1;
    }

    effect_result = try_apply_paralysis_effect(actor, action_arg_1, action_arg_2);
    return (u32)~effect_result >> 31;
}
