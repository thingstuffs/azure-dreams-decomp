#include "common.h"
#include "shared/sprite_frame_state.h"
#include "town/map/animation.h"
#include "shared/object_node.h"
#include "shared/dungeon_delay_views.h"
#include "engine/node.h"
#include "town/map.h"
#include "town/map/state.h"

/* Sets up the white points effect: its four-phase update, random point drawing, starting values and a Z of -96
 * units. */
void initialize_white_points_effect(TownObjectRecord *objectState, ObjectPosition *position, struct SpriteFrameState *unused_sprite) {
    ObjectNodeHeader *objectHeader;

    objectHeader = NODE_HEADER(objectState);
    objectHeader->update_callback = &update_four_phase_animation;
    register_node(objectHeader, &draw_randomized_white_points);
    objectState->work_97 = 0x48;
    objectState->phase = 0;
    objectState->timer = 0;
    objectState->unk_66 = 0;
    position->z.v = WORLD_UNITS(-96);
}
