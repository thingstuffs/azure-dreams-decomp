/* Places the three parts of the status display and sets the two HP bar fills from the current and maximum HP. */
#include "town/shop/display_element_layout_g00630.h"
#include "town/shop.h"

/* Sizes the HP bar for the amount: its right end stays at x 64, the width is amount / 4 + 1, or 64 from 300 on. */
void *set_hp_bar_fill_width(SpritePartCommand *command, s16 amount) {
    void *result;
    s32 remaining;
    s32 bar_width;

    if (amount < 300) {
        s32 quotient = amount / 4;

        bar_width = quotient + 1;
    } else {
        bar_width = 64;
    }

    remaining = 64;
    remaining -= bar_width;
    command->offset_x = remaining;
    result = command;

    command->data.texture.width = bar_width;
    return result;
}

/* Places the status display's three parts, gives them their sprites and sets the HP bar from the actor's HP and
 * maximum HP. */
void *layout_status_parts_with_hp_bar(ActorRecord *actor, ItemMenuPart **elements, SpritePartCommand *texture) {
    elements[0]->position->x = -0x38;
    elements[0]->position->y = 8;
    elements[0]->handler = status_display_shared_sprite_commands;
    elements[1]->position->x = -0x38;
    elements[1]->position->y = 8;
    elements[1]->handler = texture;
    elements[2]->position->x = -0x18;
    elements[2]->position->y = 0x30;
    elements[2]->handler = hp_bar_sprite_commands;
    set_hp_bar_fill_width(&hp_bar_sprite_commands[0], actor->creature.hp);
    set_hp_bar_fill_width(&hp_bar_sprite_commands[1], actor->creature.max_hp);
    return elements;
}
