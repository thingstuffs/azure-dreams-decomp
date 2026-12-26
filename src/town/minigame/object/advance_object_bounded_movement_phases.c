#include "common.h"
#include "town/map.h"
#include "town/minigame/object.h"
#include "shared/game_state.h"


/* Advance the object through bounded movement phases and trigger a timed event. */
void advance_object_bounded_movement_phases(BoundedMovementObject *object, ObjectPosition *position) {
    ObjectPosition event_pos;
    u16 linked_state;
    TownObjectRecord *linked = object->linked_object;

    linked_state = linked->phase;
    if ((linked_state & 1) && object->movement_state == 0)
        object->movement_state = linked_state;
    switch (object->movement_state) {
    case 1:
        position->y.v += WORLD_UNITS(4);
        if (position->y.v > 0x023FFFFF) {
            position->y.v = WORLD_UNITS(0x240);
            object->movement_state++;
            return;
        }
        return;

    case 2:
        position->x.v += WORLD_UNITS(4);
        if (position->x.v == WORLD_UNITS(0x1000)) {
            if ((GAME_STATE->town_money % 1000U) == 777U) {
                event_pos.x.v = WORLD_UNITS(0xFA0);
                event_pos.y.v = position->y.v;
                event_pos.z.v = WORLD_UNITS(-8);
                create_directional_sprite_effect(&event_pos, 0x200);
            }
        }
        if (position->x.v > 0x105FFFFF) {
            position->x.v = WORLD_UNITS(0x1060);
            object->movement_state = 0;
            return;
        }
        return;

    case 3:
        position->x.v += WORLD_UNITS(-4);
        if (position->x.v <= WORLD_UNITS(0xFA0)) {
            position->x.v = WORLD_UNITS(0xFA0);
        } else {
            return;
        }
        object->movement_state++;
        return;

    case 4:
        position->y.v += WORLD_UNITS(-4);
        if (position->y.v > WORLD_UNITS(0x230))
            return;
        position->y.v = WORLD_UNITS(0x230);
        object->movement_state = 0;
        return;
    case 0:
        return;
    }
}
