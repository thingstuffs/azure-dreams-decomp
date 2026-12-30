#include "common.h"
#include "town/menu/target_adjustment.h"
#include "town/menu.h"
#include "shared/sprite_frame_state.h"

void decrement_sprite_angle_y(struct DoorProjectionChild *unused_child, struct ObjectPosition *unused_position,
                              SpriteFrameState *sprite) {
    sprite->angle_y -= 4;
}
