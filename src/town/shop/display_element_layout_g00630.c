/* Lay out three display elements and complementary values. */
#include "town/shop/display_element_layout_g00630.h"
#include "town/shop.h"

/* Set two entry bytes to complementary values derived from the amount. */
void *set_hp_bar_fill_width(SpritePartCommand *command, s16 amount) {
    void *result;
    s32 remaining;
    s32 hidden_v1;

    if (amount < 300) {
        s32 quotient = amount / 4;

        hidden_v1 = quotient + 1;
    } else {
        hidden_v1 = 64;
    }

    remaining = 64;
    remaining -= hidden_v1;
    command->offset_x = remaining;
    result = command;

    command->data.texture.width = hidden_v1;
    return result;
}

/* Places the status display's three parts, gives them their sprites and sets the HP bar from the actor's HP and
 * maximum HP. */
void *layout_status_parts_with_hp_bar(ActorRecord *actor, ItemMenuPart **elements, SpritePartCommand *content) {
    elements[0]->position->x = -0x38;
    elements[0]->position->y = 8;
    elements[0]->handler = status_display_shared_sprite_commands;
    elements[1]->position->x = -0x38;
    elements[1]->position->y = 8;
    elements[1]->handler = content;
    elements[2]->position->x = -0x18;
    elements[2]->position->y = 0x30;
    elements[2]->handler = hp_bar_sprite_commands;
    set_hp_bar_fill_width(&hp_bar_sprite_commands[0], actor->creature.hp);
    set_hp_bar_fill_width(&hp_bar_sprite_commands[1], actor->creature.max_hp);
    return elements;
}
