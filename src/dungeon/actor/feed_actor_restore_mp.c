#include "dungeon/actor/status.h"
#include "shared/actor_status_ids.h"
#include "shared/actor_status_flags.h"
#include "common.h"
#include "engine/entity/effect_slots.h"
#include "shared/item_ids.h"
#include "shared/dungeon_item_entries.h"
#include "shared/entity.h"
#include "dungeon/actor.h"
#include "dungeon/item.h"
#include "dungeon/item/message.h"
#include "dungeon/system.h"

#include "shared/dungeon_floor.h"
#include "shared/entity_action_selectors.h"
#include "shared/audio_commands.h"

/* Feeds the actor: restores MP by gain mode and item, up to its maximum, and returns the mode used (0 if anorexia
 * refuses the food). */
s32 feed_actor_restore_mp(ActorRecord *actor, s32 mode, DungeonItemEntry *item) {
    void *message;
    s32 mp_fixed;
    void *base_message;
    s32 old_mp_fixed;

    base_message = get_unused_text_buffer();
    message = base_message;
    if (get_entity_effect_value(&actor->creature, STATUS_ANOREXIA) != 0) {
        clear_byte_and_advance(expand_text_control_codes(feed_period,
                                    append_entity_display_text(actor,
                                                  expand_text_control_codes(feed_refused_anorexia_text, base_message))));
        display_text_with_fullwidth_adjustment(base_message);
        return 0;
    }

    if ((mode == FEED_GAIN_LARGE) && (item != NULL)) {
        if ((item->kind == ITEM_KIND_FRUIT) && (item->subtype == ITEM_PITA_FRUIT)) {
            mode = FEED_GAIN_MEDIUM;
        } else if ((item->kind == ITEM_KIND_GOODS) && (item->subtype == ITEM_MEAT)) {
            mode = FEED_GAIN_MEDIUM;
        }
    }

    mp_fixed = *(u16 *)&actor->creature.mp_fraction;
    old_mp_fixed = mp_fixed;
    switch (mode) {
    case FEED_GAIN_NONE:
        message = expand_text_control_codes(feed_period,
                                append_entity_display_text(actor,
                                              expand_text_control_codes(feed_no_mp_gain_text, message)));
        break;
    case FEED_GAIN_SMALL:
        message = append_entity_display_text(actor, message);
        message = expand_text_control_codes(feed_small_mp_gain_text, message);
        mp_fixed += MP_POINTS(3);
        break;
    case FEED_GAIN_MEDIUM:
        message = expand_text_control_codes(feed_medium_mp_gain_text, append_entity_display_text(actor, message));
        if ((item != NULL) && (item->kind == ITEM_KIND_GOODS) && (item->subtype == ITEM_MEAT)) {
            mp_fixed += MP_POINTS(10);
        } else {
            mp_fixed += MP_POINTS(50);
        }
        break;
    case FEED_GAIN_LARGE:
        message = expand_text_control_codes(feed_large_mp_gain_text, append_entity_display_text(actor, message));
        mp_fixed += MP_POINTS(100);
        break;
    }

    if (item != NULL) {
        clear_byte_and_advance(message);
        display_text_with_fullwidth_adjustment(base_message);
    } else if (mode == FEED_GAIN_NONE) {
        clear_byte_and_advance(message);
        display_text_with_fullwidth_adjustment(base_message);
    }
    if (old_mp_fixed != mp_fixed) {
        play_sound_if_enabled(AUDIO_FEED_OR_GRAB);
    }
    /*
     * BUG: exactly 0x10000 is not saturated and becomes zero in the u16 MP store. The overflow check should
     * include equality so feeding fills MP instead of emptying it.
     */
    if (mp_fixed > MP_FIXED_LIMIT) {
        mp_fixed = MP_FIXED_MAX;
    }
    *(u16 *)&actor->creature.mp_fraction = mp_fixed;
    if (actor->creature.mp != 0) {
        actor->creature.state_flags &= ~ACTOR_MP_EMPTY;
    }
    if (actor->creature.max_mp < actor->creature.mp) {
        actor->creature.mp = actor->creature.max_mp;
        actor->creature.mp_fraction = MP_FRACTION_MAX;
    }
    return mode;
}
