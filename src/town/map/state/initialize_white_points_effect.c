#include "common.h"
#include "shared/sprite_frame_state.h"
#include "town/map/animation.h"
#include "shared/object_node.h"
#include "shared/dungeon_delay_views.h"
#include "engine/node.h"
#include "town/map.h"
#include "town/map/state.h"

   /* arg1 in initialize_white_points_effect */

/* Initializes an object's header and state, including its associated state value. */
void initialize_white_points_effect(void *body, ObjectPosition *placement, struct SpriteFrameState *unused_sprite) {
    TownObjectRecord *objectState = (TownObjectRecord *)body;
    ObjectPosition *associatedState = placement;

    ObjectNodeHeader *objectHeader;

    objectHeader = NODE_HEADER(objectState);
    objectHeader->update_callback = &update_four_phase_animation;
    register_node(objectHeader, &draw_randomized_white_points);
    objectState->work_97 = 0x48;
    objectState->phase = 0;
    objectState->timer = 0;
    objectState->unk_66 = 0;
    associatedState->z.v = 0xFFA00000;
}
