/* Choose the collar slot for a familiar and highlight its button. */
/* Choose the collar slot for a familiar and highlight its button. */
#include "dungeon/menu_cache_familiar_prompt.h"

static const u8 cached_familiar_slot_highlights[4][2] = {
    {1, 0}, {0, 1}, {0, 0}, {0, 0},
};

void shade_familiar_slot(ItemMenuPart *part, s32 highlight) {
    u8 shade = highlight ? COLOR_NEUTRAL_LEVEL : 0x50;
    ItemMenuPartPosition *position = part->position;

    position->color.c.r = position->color.c.g = position->color.c.b = shade;
}

void shade_familiar_assignment_slots(ItemMenuPart **parts, s32 slot) {
    shade_familiar_slot(parts[PROMPT_R2_BUTTON], cached_familiar_slot_highlights[slot][COLLAR_SLOT_RED]);
    shade_familiar_slot(parts[PROMPT_L2_BUTTON], cached_familiar_slot_highlights[slot][COLLAR_SLOT_BLUE]);
}

/* Keep an assigned collar. With both collars unlocked, prefer the free one, keep the requested one if both are empty and default to red if both are occupied. */
/* Keep an assigned collar. With both collars unlocked, prefer the free one, keep the requested one if both are empty and default to red if both are occupied. */
s32 select_familiar_assignment_slot(ActorRecord *actor, s32 requested_slot, s32 available_mask) {
    s32 slot = get_menu_actor_index(actor);

    if (slot == MENU_ACTOR_NO_FAMILIAR_SLOT) {
        s32 active_mask = get_menu_actor_mask();

        slot = COLLAR_SLOT_RED;
        if (available_mask == PROMPT_BOTH_AVAILABLE) {
            slot = COLLAR_SLOT_BLUE;
            if (active_mask != MENU_ACTOR_MASK_R2) {
                slot = COLLAR_SLOT_RED;
                if (active_mask == MENU_ACTOR_MASK_EMPTY) {
                    slot = requested_slot;
                }
            }
        }
    }
    return slot;
}
