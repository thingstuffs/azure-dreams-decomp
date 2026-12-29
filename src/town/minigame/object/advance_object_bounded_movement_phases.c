#include "common.h"
#include "town/map.h"
#include "town/minigame/object.h"
#include "shared/game_state.h"
#include "shared/direction.h"

enum {
    BOUNDED_IDLE = 0,
    BOUNDED_OUT_Y = 1,
    BOUNDED_OUT_X = 2,
    BOUNDED_BACK_X = 3,
    BOUNDED_BACK_Y = 4
};


/* Moves the object along its path when the linked object asks; on one leg, town money ending in 777 makes a sprite
 * effect appear. */
void advance_object_bounded_movement_phases(BoundedMovementObject *object, ObjectPosition *position) {
    ObjectPosition event_pos;
    u16 linked_state;
    TownObjectRecord *linked = object->linked_object;

    linked_state = linked->phase;
    if ((linked_state & NEARBY_ACTIVE_BIT) && object->movement_state == BOUNDED_IDLE)
        object->movement_state = linked_state;
    switch (object->movement_state) {
    case BOUNDED_OUT_Y:
        position->y.v += WORLD_UNITS(4);
        if (position->y.v > 0x023FFFFF) {
            position->y.v = WORLD_UNITS(0x240);
            object->movement_state++;
            return;
        }
        return;

    case BOUNDED_OUT_X:
        position->x.v += WORLD_UNITS(4);
        if (position->x.v == WORLD_UNITS(0x1000)) {
            if ((GAME_STATE->town_money % 1000U) == 777U) {
                event_pos.x.v = WORLD_UNITS(0xFA0);
                event_pos.y.v = position->y.v;
                event_pos.z.v = WORLD_UNITS(-8);
                create_directional_sprite_effect(&event_pos, ANGLE_STEP);
            }
        }
        if (position->x.v > 0x105FFFFF) {
            position->x.v = WORLD_UNITS(0x1060);
            object->movement_state = BOUNDED_IDLE;
            return;
        }
        return;

    case BOUNDED_BACK_X:
        position->x.v += WORLD_UNITS(-4);
        if (position->x.v <= WORLD_UNITS(0xFA0)) {
            position->x.v = WORLD_UNITS(0xFA0);
        } else {
            return;
        }
        object->movement_state++;
        return;

    case BOUNDED_BACK_Y:
        position->y.v += WORLD_UNITS(-4);
        if (position->y.v > WORLD_UNITS(0x230))
            return;
        position->y.v = WORLD_UNITS(0x230);
        object->movement_state = BOUNDED_IDLE;
        return;
    case BOUNDED_IDLE:
        return;
    }
}
