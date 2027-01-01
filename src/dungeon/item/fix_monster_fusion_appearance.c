#include "shared/monster_ids.h"
#include "dungeon/item/message.h"
#include "dungeon/actor/status.h"
#include "dungeon/player/state.h"

struct ObjectNodeHeader;
#include "shared/entity_action_selectors.h"
#include "common.h"
#include "shared/tile_object.h"
#include "shared/entity_objects.h"
#include "shared/record_ptrs.h"
#include "shared/dungeon_status.h"

#include "dungeon/player/item.h"
#include "dungeon/system.h"
#include "dungeon/item.h"
#include "dungeon/actor.h"
#include "dungeon/effect/shade.h"

struct DungeonItemEntry;

#include "shared/dungeon_floor.h"
#include "shared/actor_property_flags.h"
#include "shared/audio_commands.h"
#include "shared/item_ids.h"

/* On feeding, an empty-handed monster with species ID at least MONSTER_KEWNE keeps the item and gains the
 * appearance talent if it accepts the item and lacks the talent. Otherwise try to drop the item.
 * If placement fails, the item is lost. */
s32 fix_monster_fusion_appearance(ActorRecord *entity, DungeonItemEntry *item, s16 action_type) {
    s16 stored;
    ActorRecord *call_entity;
    u8 *message_start;
    s32 stored_copy;
    u8 *text_cursor;

    stored = 0;
    if (entity == &dungeon_player_actor->actor) {
        dungeon_player_actor->pending_item_action = item;
        begin_player_eating(entity, &view_reference_entity, &reference_tile_object, entity);
        return 0;
    }

    if (!ITEM_TARGET_IS_RESUMED(entity)) {
        show_item_feeding_or_hit_message(entity, item, action_type);
        /*
         * BUG: Frog species 0x2E passes this restriction even when the saved species is Hikewne. Ovum can then
         * make that Hikewne survive fusion despite its normal absorption rule.
         * Found and documented by the Azure Dreams community
         * (adrando.com/guide/bugs.html).
         */
        if (entity->creature.species >= MONSTER_KEWNE) {
            if (!(entity->creature.talent_flags & TALENT_KEEPS_APPEARANCE)) {
                if (entity->creature.carried_item.kind == ITEM_KIND_NONE) {
                    if (feed_actor_restore_mp(entity,
                                              (species_feed_gains[entity->creature.species] >> FEED_MEDICINE_SHIFT) &
                                                  FEED_GAIN_MASK,
                                              NULL) == 0) {
                        place_actor_item(entity, item);
                        return 1;
                    }
                    /* BYTES: Copy the complete carried item as a word before setting its fields. */
                    *(s32 *)&entity->creature.carried_item = *(s32 *)item;
                    entity->creature.carried_item.subtype = item->subtype;
                    entity->creature.carried_item.kind = item->kind;
                    entity->creature.carried_item.amount = item->amount;
                    entity->creature.carried_item.flags = item->flags;
                    entity->creature.talent_flags |= TALENT_KEEPS_APPEARANCE;
                    create_colored_effect_with_event(NODE_HEADER(entity), 0x20A0A0, AUDIO_ITEM_BENEFIT);
                    stored = 1;
                    if (entity->creature.property_flags & ACTOR_PARTY_MEMBER) {
                        display_message_after_actor_name(entity, fusion_appearance_fix_message);
                    }
                }
            }
        }
    }

    stored_copy = stored;
    if (stored_copy == 0 &&
        ((entity->creature.species < MONSTER_KEWNE) ||
         (entity->creature.talent_flags & TALENT_KEEPS_APPEARANCE) ||
         (entity->creature.carried_item.kind != ITEM_KIND_NONE))) {
        text_cursor = get_unused_text_buffer();
        call_entity = entity;
        message_start = text_cursor;
        text_cursor = append_entity_display_text(call_entity, message_start);
        clear_byte_and_advance(expand_text_control_codes(
            fusion_appearance_fix_period,
            append_item_name_with_value(item,
                                        expand_text_control_codes(fusion_appearance_fix_lead_text, text_cursor))));
        display_text_with_fullwidth_adjustment(message_start);
        place_actor_item(entity, item);
        return 1;
    }
    clear_item_slot(item);
    g_dungeon_status.activity_counts.parts.pending_action_count--;
    return 1;
}
