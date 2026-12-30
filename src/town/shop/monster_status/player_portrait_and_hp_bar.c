#include "town/shop/monster_status/player_portrait_and_hp_bar.h"
#include "town/shop.h"
#include "town/shop/object.h"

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

/* hp_bar_sprite_commands contains the two widths of the player HP bar. */
enum HpBarCommand {
    HP_BAR_CURRENT = 0, /* Set the fill from current HP */
    HP_BAR_MAXIMUM = 1, /* Set the bar extent from maximum HP */
};

/* The town player layout puts the HP bar in the elements array. */
enum TownPlayerPart {
    TOWN_PLAYER_HP_BAR = 2, /* Draw the current and maximum HP bars below the player picture */
};

/* Places the status display's three parts, gives them their sprites and sets the HP bar from the actor's HP and
 * maximum HP. */
void *layout_status_parts_with_hp_bar(ActorRecord *actor, ItemMenuPart **elements, SpritePartCommand *texture) {
    elements[STATUS_PART_SHARED_SPRITE]->position->x = -0x38;
    elements[STATUS_PART_SHARED_SPRITE]->position->y = 8;
    elements[STATUS_PART_SHARED_SPRITE]->handler = status_display_shared_sprite_commands;
    elements[STATUS_PART_PICTURE]->position->x = -0x38;
    elements[STATUS_PART_PICTURE]->position->y = 8;
    elements[STATUS_PART_PICTURE]->handler = texture;
    elements[TOWN_PLAYER_HP_BAR]->position->x = -0x18;
    elements[TOWN_PLAYER_HP_BAR]->position->y = 0x30;
    elements[TOWN_PLAYER_HP_BAR]->handler = hp_bar_sprite_commands;
    set_hp_bar_fill_width(&hp_bar_sprite_commands[HP_BAR_CURRENT], actor->creature.hp);
    set_hp_bar_fill_width(&hp_bar_sprite_commands[HP_BAR_MAXIMUM], actor->creature.max_hp);
    return elements;
}
