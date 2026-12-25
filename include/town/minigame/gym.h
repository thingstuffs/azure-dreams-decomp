#ifndef TOWN_MINIGAME_GYM_H
#define TOWN_MINIGAME_GYM_H
#include "common.h"
#include "town/scene/collision.h"
#include "shared/entity.h"

extern s16 gym_lane;
extern s16 gym_lane_delay;
extern s16 gym_lane_positions[];

/* Controller body created by initialize_gym_minigame and linked at the
 * first word of every score object. Score updates signal flags 1/2 and
 * read the score signed; the controller initializes it unsigned. */

typedef struct GymState {
    s16 state;
    s16 timer;
    u8 pad_04[2];
    u16 flags;
    s16 score;
} GymState;

/* The gym initializer links this sprite to its controller and installs the
 * phase callback, which reads the controller's state through the first word. */
typedef struct GymPhaseSpriteBody {
    GymState *controller;
    SceneCollider scene_node;
    u8 pad_1C[0x30];
    const u8 *interaction_script;
} GymPhaseSpriteBody;

typedef struct GymScoreObject {
    /* PAD: Bytes 0x04-0x4F keep the body layout.
     * Nothing uses them after the node is cleared. Observed from creation to removal. */
    GymState *controller;
    u8 pad_04[0x4C];
    s16 state;
    s16 timer;
    s16 target;
} GymScoreObject;

void update_gym_minigame(GymState *state_obj);

extern const u8 gym_empty_interaction_script[];
extern CollisionBounds gym_phase_sprite_collision_bounds;
extern s16 gym_view_reference_x;
extern char *gym_score_text_buffer_pointers[2];
extern char *gym_finish_banner_text_pointer;
void gym_object_callback(void *body, struct ObjectPosition *position, struct SpriteFrameState *sprite);
#endif
