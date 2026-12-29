#include "shared/sprite_frame_state.h"
#include "town/minigame/object.h"
#include "common.h"
#include "town/minigame.h"

/* Add 0x20 to the gym mesh's Y angle each update. */
void rotate_gym_mesh_y(GymMeshWork *work, ObjectPosition *position, LitMeshSprite *sprite) {
    sprite->rotation[1] += 0x20;
}
