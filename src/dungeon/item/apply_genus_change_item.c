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
#include "shared/audio_commands.h"
#include "shared/spell_ids.h"

struct DroppedObjectMotionBody;
/* Change a monster's element and adjust its spells if it accepts the seed. Report the change only for party
 * members. When player use resumes, show a message and leave the player's element alone. */
s32 apply_genus_change_item(ActorRecord *target, DungeonItemEntry *item, s16 action_type,
                            struct DroppedObjectMotionBody *unused) {

    u8 *message;
    u8 *message_end;
    s32 slot_index;
    ActorAbility *slot;

    if (target == &dungeon_player_actor->actor) {
        dungeon_player_actor->pending_item_action = item;
        begin_player_eating(target, &view_reference_entity, &reference_tile_object, target);
        return 0;
    }
    if (!ITEM_TARGET_IS_RESUMED(target)) {
        ObjectNodeHeader *effect_target;
        s32 color;
        s32 sound_id;
        s32 item_subtype;

        show_item_feeding_or_hit_message(target, item, action_type);
        if (feed_actor_restore_mp(
                target, (species_feed_gains[target->creature.species] >> FEED_MEDICINE_SHIFT) & FEED_GAIN_MASK, NULL) ==
            0) {
            place_actor_item(target, item);
            return 1;
        }
        target->creature.property_flags &= ~ACTOR_ELEMENT_MASK;
        target->creature.state_flags &= ~ACTOR_ELEMENT_MASK;
        item_subtype = item->subtype;
        if (item_subtype == ITEM_LIGHT_SEED) {
            message = genus_change_fire_text;
            effect_target = NODE_HEADER(target);
            color = 0xF0;
            sound_id = AUDIO_GENUS_CHANGE;
            target->creature.property_flags |= ACTOR_ELEMENT_FIRE;
            target->creature.state_flags |= ACTOR_ELEMENT_FIRE;
        } else if (item_subtype == ITEM_SEA_SEED) {
            message = genus_change_water_text;
            effect_target = NODE_HEADER(target);
            color = 0xF00000;
            sound_id = AUDIO_GENUS_CHANGE;
            target->creature.property_flags |= ACTOR_ELEMENT_WATER;
            target->creature.state_flags |= ACTOR_ELEMENT_WATER;
        } else {
            message = genus_change_text;
            effect_target = NODE_HEADER(target);
            color = 0xF000;
            sound_id = AUDIO_GENUS_CHANGE;
            target->creature.property_flags |= ACTOR_ELEMENT_WIND;
            target->creature.state_flags |= ACTOR_ELEMENT_WIND;
        }
        create_colored_effect_with_sound(effect_target, color, sound_id);
        set_monster_sprite_clut_by_class(target);

        slot = target->creature.abilities;
        for (slot_index = 0; slot_index < ACTOR_ABILITY_COUNT; slot_index++, slot++) {
            if (slot->id != SPELL_NONE) {
                s32 spell_id = slot->id;
                s32 property_flags = target->creature.property_flags;

                if (((spell_definitions[spell_id].element_flags & ACTOR_ELEMENT_MASK) & property_flags) == 0) {
                    if (property_flags & ACTOR_ELEMENT_FIRE) {
                        slot->id = ((spell_id - 1) / 3) * 3 + SPELL_FIRE_POSITION;
                    } else if (property_flags & ACTOR_ELEMENT_WATER) {
                        slot->id = ((spell_id - 1) / 3) * 3 + SPELL_WATER_POSITION;
                    } else if (property_flags & ACTOR_ELEMENT_WIND) {
                        slot->id = ((spell_id - 1) / 3) * 3 + SPELL_WIND_POSITION;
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

    clear_item_slot(item);
    g_dungeon_status.activity_counts.parts.pending_action_count -= 1;
    return 1;
}
