#include "dungeon/actor/status.h"
#include "shared/entity_action_selectors.h"
#include "shared/dungeon_item_entries.h"
#include "shared/item_ids.h"
#include "common.h"
#include "shared/tile_object.h"
#include "shared/entity_objects.h"
#include "shared/entity.h"
#include "shared/record_ptrs.h"
#include "shared/dungeon_status.h"
#include "dungeon/item.h"
#include "dungeon/player/item.h"
#include "dungeon/item/message.h"
#include "dungeon/player.h"

#include "dungeon/player/state.h"
#include "dungeon/actor.h"
#include "dungeon/system.h"

#include "dungeon/data.h"

struct DroppedObjectMotionBody;
/* Raise the player's uncursed sword or Trained Wand by one, up to 99. A monster can eat the item and a throw uses
 * it to attack. */
s32 use_item_to_upgrade_weapon(ActorRecord *target, DungeonItemEntry *item, s16 action_type,
                               struct DroppedObjectMotionBody *thrown) {
    PlayerRecord *player;
    DungeonItemEntry *weapon;
    u8 *message_start;
    u8 *text_cursor;
    u8 *article_end;
    u8 *name_start;
    u8 *name_end;
    u8 weapon_kind;

    if (action_type == ITEM_ACTION_THROW_HIT) {
        return resolve_item_attack(item, thrown);
    }

    player = dungeon_player_actor;
    if (target == &player->actor) {
        player->pending_item_action = item;
        begin_mode_selected_item_action(&player->actor, &view_reference_entity, &reference_tile_object, &player->actor);
        item->flags &= ~ITEM_IN_USE;
        return 0;
    }

    if (!ITEM_TARGET_IS_RESUMED(target)) {

        display_actor_item_status_message(target, item);

        if (feed_actor_restore_mp(target, species_feed_gains[target->creature.species] & FEED_GAIN_MASK, NULL) == 0) {
            place_actor_item(target, item);
            return 1;
        }
    } else {
        weapon = player->actor.creature.weapon;
        if (weapon != NULL) {
            if (!(item->flags & ITEM_IN_USE)) {
                player->upgrade_effect_color = 0x202080;
                begin_player_directed_pose(player, &view_reference_entity, &reference_tile_object,
                                           player_facing_camera_direction_frames, 2);
                item->flags |= ITEM_IN_USE;
                return 0;
            }

            message_start = get_unused_text_buffer();
            text_cursor = message_start;
            weapon_kind = weapon->kind;
            if (weapon_kind == ITEM_KIND_SWORD ||
                (weapon_kind == ITEM_KIND_WAND && weapon->subtype == ITEM_TRAINED_WAND)) {
                if (!(weapon->flags & ITEM_CURSED)) {
                    text_cursor = append_item_name_with_affixes(weapon, message_start);
                    if (weapon->amount < 0x63) {
                        weapon->amount++;
                    }
                    text_cursor = append_article_a_and_two_sevens(
                        expand_text_control_codes(weapon_upgrade_lead_text, text_cursor));
                    article_end = text_cursor - 2;
                    text_cursor = expand_text_control_codes(weapon_upgrade_space_text, text_cursor);
                    name_end = append_item_name_with_value(weapon, text_cursor);
                    name_start = text_cursor;
                    text_cursor = name_end;
                    append_article_n_before_fullwidth_vowel(article_end, name_start);
                    text_cursor = expand_text_control_codes(weapon_upgrade_period, text_cursor);
                } else {
                    text_cursor = expand_text_control_codes(weapon_upgrade_cursed_item_message,
                                                            append_item_name_with_value(weapon, message_start));
                }
            } else {
                text_cursor = expand_text_control_codes(weapon_upgrade_wrong_item_message,
                                                        append_item_name_with_value(weapon, text_cursor));
            }
            clear_byte_and_advance(text_cursor);
            display_text_with_fullwidth_adjustment(message_start);
        } else {
            display_formatted_context_message(weapon_upgrade_no_equipment_message);
        }
    }

    g_dungeon_status.activity_counts.parts.pending_action_count--;
    clear_item_slot(item);
    return 1;
}
