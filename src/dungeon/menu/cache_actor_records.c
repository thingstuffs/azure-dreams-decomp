#include "dungeon/menu_cache.h"

static inline PlayerRecord *menu_player(void)
{
    return (PlayerRecord *)primary_actor_record;
}

s32 get_menu_actor_index(ActorRecord *actor)
{
    PlayerRecord *player;

    if (actor == primary_actor_record->tail.player.familiars[0]) {
        return 0;
    }
    if (actor == primary_actor_record->tail.player.familiars[1]) {
        return 1;
    }
    player = menu_player();
    if (player->menu_alternate[0] != 0) {
        if (actor == player->menu_alternate[0]) {
            return 0;
        }
    }
    /* BYTES: Preserve the separate primary actor load for the second slot. */
    player = menu_player();
    if (player->menu_alternate[1] != 0) {
        if (actor == player->menu_alternate[1]) {
            return 1;
        }
    }
    return 2;
}

ActorRecord *get_menu_actor(s32 index)
{
    ActorRecord *actor;
    if (index == 2) {
        actor = primary_actor_record;
    } else {
        actor = primary_actor_record->tail.player.familiars[index];
    }
    return actor;
}

s32 get_menu_actor_mask(void)
{
    s32 mask = primary_actor_record->tail.player.familiars[0] != 0;
    if (primary_actor_record->tail.player.familiars[1] != 0) {
        mask |= 2;
    }
    return mask;
}

s32 list_menu_actor_records(ActorRecord **records, s32 include_primary)
{
    s32 count = 0;
    if (include_primary) {
        records[0] = primary_actor_record;
        count = 1;
    }
    if (primary_actor_record->tail.player.familiars[1] != 0) {
        records[count] = primary_actor_record->tail.player.familiars[1];
        count++;
    }
    if (primary_actor_record->tail.player.familiars[0] != 0) {
        records[count] = primary_actor_record->tail.player.familiars[0];
        count++;
    }
    return count;
}

s32 list_menu_actor_records_with_primary(ActorRecord **records)
{
    return list_menu_actor_records(records, 1);
}

s32 list_menu_linked_actor_records(ActorRecord **records)
{
    return list_menu_actor_records(records, 0);
}

static const u8 cached_familiar_count_by_mask[4] = {0, 1, 1, 2};

/* Count the familiars available to the menu from its two status bits. */
s32 count_menu_familiars(void)
{
    return cached_familiar_count_by_mask[get_familiar_menu_state_mask()];
}
