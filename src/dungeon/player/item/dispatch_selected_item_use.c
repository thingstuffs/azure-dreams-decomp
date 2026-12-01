#include "shared/item_ids.h"
#include "common.h"
#include "shared/tile_object.h"
#include "shared/object_node.h"
#include "m2c_compat.h"
#include "records/Rec_D_80082EB0.h"
#include "records/Rec_func_8008ACDC_arg0.h"
#include "dungeon/item/actor_target.h"
#include "dungeon/player.h"
#include "dungeon/player/item.h"
struct S_80098614_0;


typedef struct S_80095538_4 {
    u8 pad_00[0x1];
    u8 unk_01;
} S_80095538_4;   /* ((Rec_D_80082EB0 *)(&D_80082EB0))->unk_00.as_pv in dispatch_selected_item_use */

typedef struct S_80095538_1 {
    union { s32 s; void * u; } unk_00;   /* accessed as both */
    s32 unk_04;
} S_80095538_1;   /* &D_80082EB0 in dispatch_selected_item_use */

/* Dispatches an item effect or equipment update according to the item type. */
s16 dispatch_selected_item_use(PlayerRecord *player, s16 item_id, s16 other_item_id) {
    ObjectPosition *position;
    SpriteFrameState *saved_sprite;
    s16 result;
    u8 item_type;
    ActorRecord *actor = &player->actor;
    void *equipment_item;
    void *accessory_item;

    position = NODE_HEADER(player)->position;
    saved_sprite = NODE_HEADER(player)->sprite;
    result = 1;
    ((S_80095538_1 *)(&reference_tile_object.selected_item))->unk_00.s = (s32)(unsigned long)select_item_record_pointer(item_id);
    if (other_item_id != 0) {
        reference_tile_object.secondary_item = (s32)(unsigned long)select_item_record_pointer(other_item_id);
    } else {
        reference_tile_object.secondary_item = 0;
    }
    item_type = ((S_80095538_4 *)(((Rec_D_80082EB0 *)(&reference_tile_object.selected_item))->unk_00))->unk_01;
    switch (item_type) {
    case ITEM_KIND_SWORD:
    case ITEM_KIND_WAND:
        equipment_item = NULL;
        if (((S_80095538_1 *)(&reference_tile_object.selected_item))->unk_00.u != actor->weapon) {
            equipment_item = ((S_80095538_1 *)(&reference_tile_object.selected_item))->unk_00.u;
        }
        equip_item_and_update_status(actor, equipment_item);
        break;
    case ITEM_KIND_SHIELD:
        accessory_item = NULL;
        if (((S_80095538_1 *)(&reference_tile_object.selected_item))->unk_00.u != actor->shield.address) {
            accessory_item = ((S_80095538_1 *)(&reference_tile_object.selected_item))->unk_00.u;
        }
        change_equipped_item_and_notify(actor, accessory_item);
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
    case 11:
    case 12:
    case 13:
    case ITEM_KIND_COIN:
        result = dispatch_dungeon_category_action(actor, ((S_80095538_1 *)(&reference_tile_object.selected_item))->unk_00.u, 3, 0);
        break;
    case ITEM_KIND_EGG:
        player->held_item = ((S_80095538_1 *)(&reference_tile_object.selected_item))->unk_00.u;
        begin_target_flagged_action(player, (s32)(unsigned long)position, saved_sprite, actor);
        break;
    case ITEM_KIND_FAMILIAR:
    case ITEM_KIND_ELEVATOR:
    case ITEM_KIND_TRAP:
    default:
        break;
    }
    return result;
}
