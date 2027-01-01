/* Initialize monster status state and entry objects. */
#include "town/shop/monster_status_initialization_g00634.h"
#include "town/shop.h"
#include "town/shop/monster_status/monster_status_opening.h"

/* Returns the sprite commands of the monster status display for the index. */
SpritePartCommand *get_status_slot_sprite_commands(s32 index) {
    return shop_monster_type_sprite_commands[index];
}

/* Sets up a monster status for the actor, shown in slot slot_index: starts its opening, gets the slot's sprite commands
 * and queues a reload. */
void init_monster_status_state(ShopFirstCallbackObject *status, struct ActorRecord *actor, s32 slot_index) {
    status->slot_index = slot_index;
    status->actor = actor;
    status->unk_0C = 0;
    status->opening_step = STATUS_FIRST_SPACING_STEP;
    status->first_callback = update_monster_status_opening;
    status->texture = get_status_slot_sprite_commands(status->slot_index);
    queue_monster_status_reload(status);
}

/* Position the monster status display, reset its panel and start opening it for the given actor and slot. */
void init_monster_status_object(ShopFirstCallbackObject *status, struct ActorRecord *actor, s32 slot_index,
                                s32 positionX, s32 positionY, s32 positionZ) {
    MenuPartCoordinate part_y;
    MenuPartCoordinate part_z;

    part_y.coordinate = positionY;
    part_z.coordinate = positionZ;
    init_positioned_display_templates(&status->display, &status->display_template, &status->display_position, positionX,
                                      part_y, part_z);
    reset_monster_status_links(status);
    init_monster_status_state(status, actor, slot_index);
}
