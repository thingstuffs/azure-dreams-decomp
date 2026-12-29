#include "shared/sprite_frame_state.h"
#include "town/minigame/object.h"
#include "common.h"
#include "shared/entity.h"
#include "town/minigame.h"

/* Subtract 0x20 from the gym mesh's X angle each update. */
void rotate_gym_mesh_x(GymMeshWork *work, ObjectPosition *position, LitMeshSprite *sprite) {
    sprite->rotation[0] -= 0x20;
}
