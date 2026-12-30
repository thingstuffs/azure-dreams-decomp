#include "common.h"
#include "shared/entity.h"
#include "town/person/position.h"
#include "town/player/motion.h"
#include "shared/sprite_frame_state.h"
#include "shared/direction.h"
#include "town/player.h"

/* Move the entity in its current direction until the movement countdown expires. */
void move_entity_in_current_direction(TownPlayerRecord *move_state, ObjectPosition *position,
                                      SpriteFrameState *sprite) {
    s16 direction;

    position->z.w.i = query_ground_height(position);
    move_state->timer--;
    if (move_state->timer < 0) {
        stop_player_and_schedule_mode_dispatch(move_state, position, sprite);
        return;
    }
    direction = move_state->facing;
    switch (direction) {
    case ANGLE_QUARTER_TURN:
        position->x.v += WORLD_UNITS(18);
        break;
    case 3 * ANGLE_QUARTER_TURN:
        position->x.v -= WORLD_UNITS(18);
        break;
    case 0:
        position->y.v += WORLD_UNITS(18);
        break;
    default:
        position->y.v -= WORLD_UNITS(18);
        break;
    }
}
