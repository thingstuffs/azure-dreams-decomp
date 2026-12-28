#include "shared/entity.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "dungeon/menu.h"
#include "shared/sprite_part_command.h"
#include "dungeon/menu/object_table_initialization_g00375.h"

/* Updates two target entries when their cached values differ from the current values. */
/* The command list of the node holds the two sprite part commands of the hit point bar. */
void update_cached_hp_bars(DungeonMenuSetupBody *cached_values, MenuDisplayNode *node) {
    ActorRecord **page;
    ActorRecord *owner;
    u8 first_value;
    u8 second_value;

    page = &primary_actor_record;
    owner = *page;
    first_value = owner->creature.hp;
    if (first_value != cached_values->cached_hp) {
        set_hud_bar_fill(node->draw_commands, owner->creature.hp);
        cached_values->cached_hp = (*page)->creature.hp;
    }
    owner = *page;
    second_value = owner->creature.max_hp;
    if (second_value != cached_values->cached_max_hp) {
        SpritePartCommand *bars = node->draw_commands;

        set_hud_bar_fill(bars + 1, owner->creature.max_hp);
        cached_values->cached_max_hp = (*page)->creature.max_hp;
    }
}
