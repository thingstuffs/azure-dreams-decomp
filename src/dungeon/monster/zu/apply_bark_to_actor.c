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
#include "shared/monster_ids.h"

/* Applies a bark: Bark Proof blocks it, a familiar not told to stand changes to its next AI mode, others may be
 * paralyzed. */
u32 apply_bark_to_actor(ActorRecord *actor, s16 chance, s16 duration) {
    s16 effect_result;
    s32 bark_proof_mask;
    s32 slot;
    ActorRecord *message_target;
    const u8 *message;
    ActorRecord *linked_object;
    s32 ai_mode;
    s32 familiar_slot;
    s32 state_offset;
    GameState *game;

    slot = COLLAR_SLOT_BLUE;
    if (actor->creature.property_flags & ACTOR_PARTY_MEMBER) {

        bark_proof_mask = TALENT_BARK_PROOF;
        do {
            linked_object = dungeon_player_actor->actor.tail.player.familiars[slot];
            if ((linked_object != NULL) && (linked_object->creature.talent_flags & bark_proof_mask)) {
                message_target = actor;
                message = status_flag_blocked_action_message;
                display_message_after_actor_name(message_target, message);
                return 0;
            }
            slot--;
        } while (slot >= COLLAR_SLOT_RED);
    } else if (actor->creature.talent_flags & TALENT_BARK_PROOF) {
        message_target = actor;
        message = status_flag_blocked_action_message;
        display_message_after_actor_name(message_target, message);
        return 0;
    }

    if (actor->creature.property_flags & ACTOR_PARTY_MEMBER) {
        ai_mode = actor->creature.ai_mode;
        if ((ai_mode != FAMILIAR_STANDS) && (actor->creature.species != MONSTER_PLAYER)) {
            actor->creature.ai_mode = ai_mode + 1;
            familiar_slot = find_player_familiar_slot(actor);
            if (familiar_slot >= 0) {
                game = GAME_STATE;
                state_offset = familiar_slot * 2;
                game->familiar_ai_mode[familiar_slot] = actor->creature.ai_mode;
            }
            display_message_after_actor_name(actor, familiar_ai_mode_advanced_message);
            return 1;
        }
        try_apply_paralysis_effect(actor, chance, duration);
        return 1;
    }

    effect_result = try_apply_paralysis_effect(actor, chance, duration);
    return (u32)~effect_result >> 31;
}
