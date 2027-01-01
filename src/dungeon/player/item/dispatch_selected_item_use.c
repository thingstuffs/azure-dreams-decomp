#include "shared/item_ids.h"
#include "common.h"
#include "shared/tile_object.h"
#include "dungeon/menu/state.h"
#include "shared/object_node.h"
#include "dungeon/item/actor_target.h"
#include "dungeon/player.h"
#include "dungeon/player/item.h"
#include "dungeon/item.h"

/* Dispatches an item effect or equipment update according to the item type. */
s16 dispatch_selected_item_use(PlayerRecord *player, s16 item_selector, s16 secondary_selector) {
    ObjectPosition *position;
    SpriteFrameState *saved_sprite;
    s16 item_result;
    u8 item_type;
    ActorRecord *actor = &player->actor;
    DungeonItemEntry *equipment_item;
    DungeonItemEntry *shield;

    position = NODE_HEADER(player)->position;
    saved_sprite = NODE_HEADER(player)->sprite;
    item_result = 1;
    selected_item_record_alias.subject.item = select_item_record_pointer(item_selector);
    if (secondary_selector != 0) {
        selected_item_record_alias.secondary_item = select_item_record_pointer(secondary_selector);
    } else {
        selected_item_record_alias.secondary_item = NULL;
    }
    item_type = selected_item_record_alias.subject.item->kind;
    switch (item_type) {
    case ITEM_KIND_SWORD:
    case ITEM_KIND_WAND:
        equipment_item = NULL;
        if (selected_item_record_alias.subject.item != actor->creature.weapon) {
            equipment_item = selected_item_record_alias.subject.item;
        }
        equip_or_remove_weapon(actor, equipment_item);
        break;
    case ITEM_KIND_SHIELD:
        shield = NULL;
        if (selected_item_record_alias.subject.item != actor->creature.shield) {
            shield = selected_item_record_alias.subject.item;
        }
        equip_or_remove_shield(actor, shield);
        break;
    case ITEM_KIND_HERB:
    case ITEM_KIND_FRUIT:
    case ITEM_KIND_SEED:
    case ITEM_KIND_BALL:
    case ITEM_KIND_SCROLL:
    case ITEM_KIND_CRYSTAL:
    case ITEM_KIND_BELL:
    case ITEM_KIND_GLASSES:
    case ITEM_KIND_LOUPE:
    case ITEM_KIND_SAND:
    case ITEM_KIND_GIFT:
    case ITEM_KIND_GOODS:
    case ITEM_KIND_TOWN_ITEM:
    case ITEM_KIND_COIN:
        item_result = dispatch_dungeon_category_action(actor, selected_item_record_alias.subject.item,
                                                       ITEM_ACTION_FROM_MENU, NULL);
        break;
    case ITEM_KIND_EGG:
        player->action_item = selected_item_record_alias.subject.item;
        begin_player_egg_hatch(player, position, saved_sprite, actor);
        break;
    case ITEM_KIND_FAMILIAR:
    case ITEM_KIND_ELEVATOR:
    case ITEM_KIND_TRAP:
    default:
        break;
    }
    return item_result;
}
