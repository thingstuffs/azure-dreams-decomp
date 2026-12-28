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


/* Uses the item that fixes a monster's appearance: a monster carrying nothing keeps it and gains that talent, else it
 * is dropped. */
s32 fix_monster_fusion_appearance(ActorRecord *entity, DungeonItemEntry *item, s16 mode) {
    s16 stored;
    void *call_entity;
    void *context_arg;
    s32 new_context;
    void *text_cursor;

    stored = 0;
    if (entity == dungeon_player_actor) {
        ((PlayerRecord *)entity)->pending_item_action = item;
        begin_player_eating(entity, &view_reference_entity, &reference_tile_object, entity);
        return 0;
    }

    if ((u32)entity < KSEG1_BASE) {
        show_item_feeding_or_hit_message(entity, item, mode);
        /*
         * BUG: Frog species 0x2E passes this restriction even when the saved species is Hikewne. Ovum can then
         * make that Hikewne survive fusion despite its normal absorption rule.
         * Found and documented by the Azure Dreams community
         * (adrando.com/guide/bugs.html).
         */
        if (entity->creature.species >= MONSTER_KEWNE) {
            if (!(entity->creature.talent_flags & TALENT_KEEPS_APPEARANCE)) {
                if (entity->creature.carried_item.kind == 0) {
                    if (feed_actor_restore_mp(entity,
                            (species_feed_gains[entity->creature.species] >> FEED_MEDICINE_SHIFT) & FEED_GAIN_MASK,
                            0) == 0) {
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
                    create_colored_effect_with_event(NODE_HEADER(entity), 0x20A0A0, 0x702);
                    stored = 1;
                    if (entity->creature.property_flags & ACTOR_PARTY_MEMBER) {
                        display_message_after_actor_name(entity, fusion_appearance_fix_message);
                    }
                }
            }
        }
    }

    new_context = stored;
    if (new_context == 0 &&
        ((entity->creature.species < MONSTER_KEWNE) ||
         (entity->creature.talent_flags & TALENT_KEEPS_APPEARANCE) ||
         (entity->creature.carried_item.kind != 0))) {
        text_cursor = get_unused_text_buffer();
        call_entity = entity;
        context_arg = text_cursor;
        text_cursor = append_entity_display_text(call_entity, context_arg);
        clear_byte_and_advance(expand_text_control_codes(fusion_appearance_fix_period, append_item_name_with_value(item, expand_text_control_codes(fusion_appearance_fix_lead_text, text_cursor))));
        display_text_with_fullwidth_adjustment(context_arg);
        place_actor_item(entity, item);
        return 1;
    }
    clear_item_slot(item);
    g_dungeon_status.activity_counts.parts.pending_action_count--;
    return 1;
}
