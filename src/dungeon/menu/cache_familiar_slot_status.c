/* Report unlocked collars and choose the markers for empty and occupied familiar slots. */
/* Report unlocked collars and choose the markers for empty and occupied familiar slots. */
#include "shared/record_ptrs.h"
#include "dungeon/menu_cache_familiar_prompt.h"
#include "shared/actor_status_flags.h"

/* Familiar slot markers: an empty slot's follows its stored state, a deployed familiar's follows whether it is aware
 * of the player. */
static SpritePartCommand *cached_familiar_slot_markers[3][3] = {
    { NULL, &cached_available_slot_markers[COLLAR_SLOT_RED], &cached_unavailable_slot_markers[COLLAR_SLOT_RED] },
    { NULL, &cached_available_slot_markers[COLLAR_SLOT_BLUE], &cached_unavailable_slot_markers[COLLAR_SLOT_BLUE] },
    { NULL, NULL, NULL },
};

s32 get_familiar_menu_state_mask(void) {
    PlayerRecord *player = dungeon_player_actor;
    s32 mask = player->familiar_slot_state[COLLAR_SLOT_RED] != COLLAR_LOCKED;

    if (player->familiar_slot_state[COLLAR_SLOT_BLUE] != COLLAR_LOCKED) {
        mask |= PROMPT_L2_AVAILABLE;
    }
    return mask;
}

SpritePartCommand *get_familiar_slot_marker(s32 slot) {
    return cached_familiar_slot_markers[slot][dungeon_player_actor->familiar_slot_state[slot]];
}

SpritePartCommand *get_assigned_familiar_marker(s32 slot) {
    s32 state = 0;

    if (slot != MENU_ACTOR_NO_FAMILIAR_SLOT) {
        ActorRecord *actor = get_cached_player_familiar(slot);

        if (actor->creature.state_flags & ACTOR_PLAYER_AWARE) {
            state = 1;
        } else {
            state = 2;
        }
    }
    return cached_familiar_slot_markers[slot][state];
}
