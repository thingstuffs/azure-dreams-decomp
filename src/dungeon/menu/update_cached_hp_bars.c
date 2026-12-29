#include "shared/entity.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "dungeon/menu.h"
#include "shared/sprite_part_command.h"
#include "dungeon/menu/object_table_initialization_g00375.h"

/* Refreshes a hit point bar command when its value, the player's HP or maximum HP, has changed. */
/* The command list of the node holds the two sprite part commands of the hit point bar. */
void update_cached_hp_bars(DungeonMenuSetupBody *cached_values, MenuDisplayNode *node) {
    ActorRecord **primary_actor_slot;
    ActorRecord *primary_actor;
    u8 hp;
    u8 max_hp;

    primary_actor_slot = &primary_actor_record;
    primary_actor = *primary_actor_slot;
    hp = primary_actor->creature.hp;
    if (hp != cached_values->cached_hp) {
        set_hud_bar_fill(node->draw_commands, primary_actor->creature.hp);
        cached_values->cached_hp = (*primary_actor_slot)->creature.hp;
    }
    primary_actor = *primary_actor_slot;
    max_hp = primary_actor->creature.max_hp;
    if (max_hp != cached_values->cached_max_hp) {
        SpritePartCommand *bars = node->draw_commands;

        set_hud_bar_fill(bars + 1, primary_actor->creature.max_hp);
        cached_values->cached_max_hp = (*primary_actor_slot)->creature.max_hp;
    }
}
