#include "shared/actor_property_flags.h"
#include "common.h"
#include "shared/dungeon_status.h"
#include "dungeon/actor/object.h"

/* Selects an object by flags and comparison keys and writes the resolved low-bit mask. */
void *choose_fusion_form_and_element(ActorRecord *first, ActorRecord *second, s16 *out_mask) {
    s16 first_mask;
    u16 resolved_mask;
    s32 first_flags;
    s32 second_flags;
    s32 choose_first;
    u16 first_traits;
    u16 second_traits;
    u32 second_key;
    u32 first_key;
    ActorRecord *selected;
    void *result;

    first_flags = first->creature.talent_flags;
    second_flags = second->creature.talent_flags;
    if (!(first_flags & second_flags & TALENT_KEEPS_APPEARANCE)) {
        if (!(first_flags & TALENT_KEEPS_APPEARANCE) && !(second_flags & TALENT_YIELDS_APPEARANCE)) {
            if ((second_flags & TALENT_KEEPS_APPEARANCE) || (first_flags & TALENT_YIELDS_APPEARANCE)) {
                selected = second;
            } else {
                first_key = first->creature.level;
                second_key = second->creature.level;
                selected = second;
                if ((first_key == second_key) &&
                    (first_key = first->creature.experience,
                     second_key = second->creature.experience,
                     (first_key == second_key))) {
                    choose_first = g_dungeon_status.turn_counter & 1;
                } else {
                    choose_first = second_key < first_key;
                }
                if (choose_first != 0) {
                    selected = first;
                }
            }
        } else {
            selected = first;
        }
        result = selected;
        first_traits = first->creature.property_flags;
        /* BYTES: the loop that runs once keeps these statements in the original order; without it they change order. */
        do {
            second_traits = second->creature.property_flags;
        } while (0);
        first_mask = first_traits & ACTOR_ELEMENT_MASK;
        resolved_mask = second_traits & ACTOR_ELEMENT_MASK;
        if (first_mask == resolved_mask) {
            resolved_mask = first_mask;
        } else if (first_traits & ACTOR_ELEMENT_FIRE) {
            resolved_mask = ACTOR_ELEMENT_FIRE;
            if (second_traits & ACTOR_ELEMENT_WATER) {
                resolved_mask = ACTOR_ELEMENT_WATER;
            }
        } else if (first_traits & ACTOR_ELEMENT_WATER) {
            resolved_mask = ACTOR_ELEMENT_WATER;
            if (second_traits & ACTOR_ELEMENT_WIND) {
                resolved_mask = ACTOR_ELEMENT_WIND;
            }
        } else if (first_traits & ACTOR_ELEMENT_WIND) {
            resolved_mask = ACTOR_ELEMENT_WIND;
            if (second_traits & ACTOR_ELEMENT_FIRE) {
                resolved_mask = ACTOR_ELEMENT_FIRE;
            }
        }
        *out_mask = resolved_mask;
        return result;
    }
    return NULL;
}
