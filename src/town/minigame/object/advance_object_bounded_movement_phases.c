#include "common.h"
#include "town/map.h"
#include "town/minigame/object.h"
#include "shared/game_state.h"


/* Advance the object through bounded movement phases and trigger a timed event. */
void advance_object_bounded_movement_phases(BoundedMovementObject *object, ObjectPosition *position) {
    ObjectPosition event_pos;
    s16 move_state;
    u16 linked_state;
    u32 state_index;
    TownObjectRecord *linked = object->linked_object;

    linked_state = linked->phase;
    if ((linked_state & 1) && object->movement_state == 0)
        object->movement_state = linked_state;
    move_state = object->movement_state;
    state_index = move_state;
    switch (state_index) {
    case 1:
        position->y.v += 0x40000;
        if (position->y.v > 0x023FFFFF) {
            position->y.v = 0x02400000;
            object->movement_state++;
            return;
        }
        return;

    case 2:
        position->x.v += 0x40000;
        if (position->x.v == 0x10000000) {
            if ((GAME_STATE->town_money % 1000U) == 777U) {
                event_pos.x.v = 0x0FA00000;
                event_pos.y.v = position->y.v;
                event_pos.z.v = -0x80000;
                create_directional_sprite_effect(&event_pos, 0x200);
            }
        }
        if (position->x.v > 0x105FFFFF) {
            position->x.v = 0x10600000;
            object->movement_state = 0;
            return;
        }
        return;

    case 3:
        position->x.v += -0x40000;
        if (position->x.v <= 0x0FA00000) {
            position->x.v = 0x0FA00000;
        } else {
            return;
        }
        object->movement_state++;
        return;

    case 4:
        position->y.v += -0x40000;
        if (position->y.v > 0x02300000)
            return;
        position->y.v = 0x02300000;
        object->movement_state = 0;
        return;
    case 0:
        return;
    }
}
