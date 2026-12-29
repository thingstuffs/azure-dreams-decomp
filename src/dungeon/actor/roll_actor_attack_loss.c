#include "common.h"
#include "dungeon/system/random.h"
#include "engine/entity.h"
#include "shared/entity.h"
#include "dungeon/actor.h"
#include "dungeon/item.h"
#include "dungeon/item/message.h"
#include "dungeon/system.h"
#include "dungeon/data.h"
#include "shared/actor_property_flags.h"
#include "shared/audio_commands.h"



/* Lowers the actor's attack by one, with a chance of `chance` in its luck value (always for 0xFF), and shows a message.
 * An attack of 1 stays, and is_actor_attack_loss_proof protects. Returns 1 when the attack was lowered. */
s32 roll_actor_attack_loss(ActorRecord *actor, s16 chance)
{
    s32 passed;
    s32 always_chance;
    ActorRecord *affected_actor;
    s32 decremented;
    s32 is_party_member;
    void *actor_or_suffix;
    s32 mod;
    void *message_start;
    u8 *text_cursor;
    u8 attack;
    s32 roll_or_chance;

    if (is_actor_attack_loss_proof(actor) != 0) {
        return 0;
    }

    roll_or_chance = generate_random_value() & 0xFFFF;
    if (actor->creature.luck != 0) {
        mod = roll_or_chance % actor->creature.luck;
    } else {
        mod = 0;
    }

    roll_or_chance = chance;
    passed = mod < roll_or_chance;
    if (!passed) {
        always_chance = 0xFF;
        if (roll_or_chance != always_chance) {
            return 0;
        }
    }

    attack = actor->creature.current_attack;
    if (attack < 2) {
        return 0;
    }

    affected_actor = actor;
    decremented = attack - 1;
    actor->creature.current_attack = decremented;
    apply_entity_effects(&affected_actor->creature);
    message_start = get_unused_text_buffer();
    text_cursor = expand_text_control_codes(attack_loss_opening_text, message_start);

    is_party_member = actor->creature.property_flags & ACTOR_PARTY_MEMBER;
    actor_or_suffix = actor;
    if (is_party_member) {
        text_cursor = append_entity_display_text(actor_or_suffix, text_cursor);
        text_cursor = expand_text_control_codes(attack_loss_named_text, text_cursor);
    } else {
        text_cursor = expand_text_control_codes(attack_loss_unnamed_text, text_cursor);
        text_cursor = append_entity_display_text(actor, text_cursor);
        actor_or_suffix = attack_loss_text;
        text_cursor = expand_text_control_codes(actor_or_suffix, text_cursor);
    }

    clear_byte_and_advance(text_cursor);
    display_text_with_fullwidth_adjustment(message_start);
    play_sound_if_enabled(AUDIO_HARM);
    return 1;
}
