#include "common.h"
#include "shared/entity.h"
#include "town/person/position.h"
#include "town/player/motion.h"
#include "shared/sprite_frame_state.h"
#include "shared/direction.h"

extern void initialize_target_and_handler_table();

/* Move the entity in its current direction until the movement countdown expires. */
void move_entity_in_current_direction(TownPlayerRecord *move_state, ObjectPosition *position, SpriteFrameState *sprite) {
    s16 direction;

    position->z.w.i = query_lowered_transform_position(position);
    move_state->timer--;
    if (move_state->timer < 0) {
        initialize_target_and_handler_table(move_state, position, sprite);
        return;
    }
    direction = move_state->facing;
    switch (direction) {
    case ANGLE_QUARTER_TURN:
        position->x.v += 0x120000;
        break;
    case 3 * ANGLE_QUARTER_TURN:
        position->x.v -= 0x120000;
        break;
    case 0:
        position->y.v += 0x120000;
        break;
    default:
        position->y.v -= 0x120000;
        break;
    }
}
