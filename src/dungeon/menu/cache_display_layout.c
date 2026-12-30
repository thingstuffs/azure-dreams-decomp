#include "slus.h"
#include "dungeon/menu_cache_familiar_prompt.h"
#include "engine/entity.h"
#include "dungeon/menu_cache_stats.h"
#include "town/shop/monster_status/player_portrait_and_hp_bar.h"

/* Position both display entries and attach the supplied content to the second. */
ItemMenuPart **layout_cached_display_pair(ActorRecord *actor, ItemMenuPart **entries, SpritePartCommand *content)
{
    entries[STATUS_PART_SHARED_SPRITE]->position->x = -0x38;
    entries[STATUS_PART_SHARED_SPRITE]->position->y = 8;
    entries[STATUS_PART_SHARED_SPRITE]->handler = status_display_shared_sprite_commands;
    entries[STATUS_PART_PICTURE]->position->x = -0x38;
    entries[STATUS_PART_PICTURE]->position->y = 8;
    entries[STATUS_PART_PICTURE]->handler = content;
    return entries;
}

/* Position the status icons and select the badge for the displayed actor. */
void layout_status_icons(ActorRecord *actor, ItemMenuPart **entries, SpritePartCommand *content)
{
    entries[STATUS_PART_SHARED_SPRITE]->position->x = -0x38;
    entries[STATUS_PART_SHARED_SPRITE]->position->y = 8;
    entries[STATUS_PART_SHARED_SPRITE]->handler = status_display_shared_sprite_commands;
    entries[STATUS_PART_PICTURE]->position->x = -0x38;
    entries[STATUS_PART_PICTURE]->position->y = 8;
    entries[STATUS_PART_PICTURE]->handler = content;
    entries[MONSTER_PANEL_ELEMENT]->position->x = -0x10;
    entries[MONSTER_PANEL_ELEMENT]->position->y = 0x16;
    entries[MONSTER_PANEL_ELEMENT]->handler = lookup_patterned_display_icon(get_actor_element_priority(actor));
    entries[MONSTER_PANEL_ASSIGNMENT_MARKER]->position->x = -1;
    entries[MONSTER_PANEL_ASSIGNMENT_MARKER]->position->y = 23;
    entries[MONSTER_PANEL_ASSIGNMENT_MARKER]->handler = get_assigned_familiar_marker(get_menu_actor_index(actor));
}
