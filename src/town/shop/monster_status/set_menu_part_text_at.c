#include "town/shop.h"
#include "shared/object_flags.h"
#include "engine/item.h"
#include "engine/node.h"
#include "engine/resource.h"
#include "engine/text.h"
#include "engine/texture.h"
#include "engine/util.h"
#include "slus.h"
#include "town.h"
#include "town/person.h"
#include "town/shop/object.h"
#include "town/shop/state.h"

void set_menu_part_text_at(ItemMenuPart *part, char *text, s32 style, s16 x, s32 y) {
    void *old_text = part->handler;
    if (old_text != NULL) {
        flag_object_for_removal(old_text);
        part->handler = NULL;
    }
    part->position->x = x;
    part->position->y = y;
    part->handler = alloc_parsed_string(text, style);
    part->position->type = MENU_PART_PARSED_STRING;
}
