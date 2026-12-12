#include "shared/entity.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "dungeon/menu.h"
#include "shared/sprite_part_command.h"
#include "dungeon/menu/object_table_initialization_g00375.h"

/* Updates two target entries when their cached values differ from the current values. */
/* target_base is the slot's display node, read as its command list: the hit point bar's two sprite part commands. */
void update_cached_hp_bars(DungeonMenuSetupBody *cached_values, u8 **target_base) {
    ActorRecord **page;
    ActorRecord *owner;
    u8 first_value;
    u8 second_value;

    page = &primary_actor_record;
    owner = *page;
    first_value = owner->hp;
    if (first_value != cached_values->cached_hp) {
        set_hud_bar_fill((SpritePartCommand *)target_base[0], owner->hp);
        cached_values->cached_hp = (*page)->hp;
    }
    owner = *page;
    second_value = owner->max_hp;
    if (second_value != cached_values->cached_max_hp) {
        set_hud_bar_fill((SpritePartCommand *)target_base[0] + 1, owner->max_hp);
        cached_values->cached_max_hp = (*page)->max_hp;
    }
}
