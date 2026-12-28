#include "dungeon/actor/status.h"
#include "shared/item_ids.h"
#include "shared/entity.h"
#include "shared/dungeon_item_entries.h"
#include "shared/actor_property_flags.h"
#include "shared/entity_action_selectors.h"
#include "common.h"
#include "shared/def_table.h"
#include "shared/tile_object.h"
#include "shared/entity_objects.h"
#include "shared/record_ptrs.h"
#include "shared/dungeon_status.h"
#include "engine/entity.h"

#include "dungeon/player/item.h"
#include "dungeon/system.h"
#include "dungeon/player/state.h"
#include "dungeon/actor.h"
#include "dungeon/item/message.h"
#include "dungeon/item.h"
#include "dungeon/data.h"
#include "dungeon/effect/shade.h"


struct DroppedObjectMotionBody;
/* Changes the target's element, updates its slots, and displays the result. */
s32 apply_genus_change_item(ActorRecord *target, DungeonItemEntry *event, s16 mode,
    struct DroppedObjectMotionBody *unused)
{

    u8 *message;
    u8 *message_end;
    s32 slot_index;
    ActorAbility *slot;

    if (target == dungeon_player_actor) {
        ((PlayerRecord *)target)->pending_item_action = event;
        begin_player_eating(target, &view_reference_entity, &reference_tile_object, target);
        return 0;
    }
    if ((u32)target < KSEG1_BASE) {
        ObjectNodeHeader *effect_target;
        s32 color_mask;
        s32 effect_code;
        s32 event_type;

        show_item_feeding_or_hit_message(target, event, mode);
        if (feed_actor_restore_mp(target, (species_feed_gains[target->creature.species] >> FEED_MEDICINE_SHIFT) & FEED_GAIN_MASK, 0) == 0) {
            place_actor_item(target, event);
            return 1;
        }
        target->creature.property_flags &= ~ACTOR_ELEMENT_MASK;
        target->creature.state_flags &= ~ACTOR_ELEMENT_MASK;
        event_type = event->subtype;
        if (event_type == ITEM_LIGHT_SEED) {
            message = genus_change_fire_text;
            effect_target = NODE_HEADER(target);
            color_mask = 0xF0;
            effect_code = 0x81C;
            target->creature.property_flags |= ACTOR_ELEMENT_FIRE;
            target->creature.state_flags |= ACTOR_ELEMENT_FIRE;
        } else if (event_type == ITEM_SEA_SEED) {
            message = genus_change_water_text;
            effect_target = NODE_HEADER(target);
            color_mask = 0xF00000;
            effect_code = 0x81C;
            target->creature.property_flags |= ACTOR_ELEMENT_WATER;
            target->creature.state_flags |= ACTOR_ELEMENT_WATER;
        } else {
            message = genus_change_text;
            effect_target = NODE_HEADER(target);
            color_mask = 0xF000;
            effect_code = 0x81C;
            target->creature.property_flags |= ACTOR_ELEMENT_WIND;
            target->creature.state_flags |= ACTOR_ELEMENT_WIND;
        }
        create_colored_effect_with_sound(effect_target, color_mask, effect_code);
        set_monster_sprite_clut_by_class(target);

        slot = target->creature.abilities;
        for (slot_index = 0; slot_index < 3; slot_index++, slot++) {
            if (slot->id != 0) {
                s32 item = slot->id;
                s32 flags = target->creature.property_flags;

                if (((spell_definitions[item].element_flags & ACTOR_ELEMENT_MASK) & flags) == 0) {
                    if (flags & ACTOR_ELEMENT_FIRE) {
                        slot->id = ((item - 1) / 3) * 3 + 1;
                    } else if (flags & ACTOR_ELEMENT_WATER) {
                        slot->id = ((item - 1) / 3) * 3 + 2;
                    } else if (flags & ACTOR_ELEMENT_WIND) {
                        slot->id = ((item - 1) / 3) * 3 + 3;
                    }
                }
            }
        }

        if (target->creature.property_flags & ACTOR_PARTY_MEMBER) {
            u8 *message_start;
            message_end = get_unused_text_buffer();
            message_start = message_end;
            message_end = append_entity_display_text(target, message_end);
            message_end = expand_text_control_codes(genus_change_lead_text, message_end);
            message_end = expand_text_control_codes(message, message_end);
            message_end = expand_text_control_codes(genus_change_period, message_end);
            clear_byte_and_advance(message_end);
            display_text_with_fullwidth_adjustment(message_start);
        }
    } else {
        u8 *message_start;
        message_end = get_unused_text_buffer();
        message_start = message_end;
        message_end = expand_text_control_codes(genus_change_other_target_lead_text, message_end);
        message_end = append_entity_display_text(target, message_end);
        message_end = expand_text_control_codes(genus_change_period, message_end);
        clear_byte_and_advance(message_end);
        display_text_with_fullwidth_adjustment(message_start);
    }

    clear_item_slot(event);
    g_dungeon_status.activity_counts.parts.pending_action_count -= 1;
    return 1;
}
