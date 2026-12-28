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
    s32 work;
    ActorRecord *object;
    s32 decremented;
    s32 named;
    void *msg;
    s32 mod;
    void *handle;
    u8 *text;
    u8 count;
    s32 signed_arg;

    if (is_actor_attack_loss_proof(actor) != 0) {
        return 0;
    }

    signed_arg = generate_random_value() & 0xFFFF;
    if (actor->creature.luck != 0) {
        mod = signed_arg % actor->creature.luck;
    } else {
        mod = 0;
    }

    signed_arg = chance;
    work = mod < signed_arg;
    if (!work) {
        work = 0xFF;
        if (signed_arg != work) {
            return 0;
        }
    }

    count = actor->creature.current_attack;
    if (count < 2) {
        return 0;
    }

    object = actor;
    decremented = count - 1;
    actor->creature.current_attack = decremented;
    apply_entity_effects(&object->creature);
    handle = get_unused_text_buffer();
    text = expand_text_control_codes(attack_loss_opening_text, handle);

    named = actor->creature.property_flags & ACTOR_PARTY_MEMBER;
    msg = actor;
    if (named) {
        text = append_entity_display_text(msg, text);
        text = expand_text_control_codes(attack_loss_named_text, text);
    } else {
        text = expand_text_control_codes(attack_loss_unnamed_text, text);
        text = append_entity_display_text(actor, text);
        msg = attack_loss_text;
        text = expand_text_control_codes(msg, text);
    }

    clear_byte_and_advance(text);
    display_text_with_fullwidth_adjustment(handle);
    play_sound_if_enabled(AUDIO_HARM);
    return 1;
}
