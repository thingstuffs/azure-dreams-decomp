#include "dungeon/spell/ladown/try_halve_actor_attack.h"
#include "frontend/libcard.h"
#include "dungeon/system.h"
#include "dungeon/item.h"
#include "shared/actor_property_flags.h"
#include "dungeon/item/message/text.h"

/* Unless a mirror catches it, tries to halve the target's current attack and shows a message and popup. A higher
 * level and less luck help. */
void halve_actor_attack_unless_reflected(ActorRecord *target, s32 level, ActorRecord *source) {
    s32 random;
    u8 *text_cursor;
    u8 *message_start;
    s32 half;
    s32 roll;
    s32 level_low;

    if (try_reflect_spell_with_mirror(target, ACTOR_ELEMENT_FIRE, source) != 0) {
        return;
    }
    random = generate_random_value() & 0xFFFF;
    if (target->creature.luck != 0) {
        roll = random % target->creature.luck;
    } else {
        roll = 0;
    }
    level_low = level & 0xFF;
    if (roll < (level_low << 5) || level_low == SPELL_VARIANT_MAGIC_BALL) {
        if (target->creature.current_attack >= 2) {
            half = (target->creature.current_attack + 1) >> 1;
            target->creature.current_attack -= half;
            text_cursor = get_unused_text_buffer();
            message_start = text_cursor;
            text_cursor = write_text_byte_and_advance(SCRIPT_OP_CLEAR_TEXT_WINDOW, message_start);
            text_cursor = append_entity_display_text(target, text_cursor);
            text_cursor = expand_text_control_codes(attack_halved_message, text_cursor);
            clear_byte_and_advance(text_cursor);
            display_text_with_fullwidth_adjustment(message_start);
            create_actor_value_popup(POPUP_STAT_HALVED | POPUP_PALETTE_DAMAGE, target, half, POPUP_SHRINK_OUT);
            return;
        }
    }
    display_message_after_actor_name(target, attack_halve_failed_message);
    create_actor_value_popup(POPUP_STAT_HALVED | POPUP_PALETTE_DAMAGE, target, POPUP_LABEL_MISS, POPUP_SHRINK_OUT);
}
