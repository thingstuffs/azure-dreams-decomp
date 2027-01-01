#ifndef TOWN_MINIGAME_GYM_H
#define TOWN_MINIGAME_GYM_H
#include "common.h"
#include "town/scene/collision.h"
#include "shared/entity.h"

struct MenuLineBody;

extern s16 gym_lane;
extern s16 gym_lane_delay;
extern s16 gym_lane_positions[];

/* Controller body created by create_gym_minigame and linked at the
 * first word of every score object. Score updates signal flags 1/2 and
 * read the score signed. */

/* GymState.flags */
enum GymFlag {
    GYM_MISSED = 1, /* one object came down without an answer: the round is over */
    GYM_LAST_DONE = 2, /* the last object goes to its place */
};

/* GymState.state. GYM_PLAY is also read as the number 32: less a tenth of the best score, it gives the ticks between
 * two objects, at least 1. */
enum GymGameState {
    GYM_BEGIN = 0,
    GYM_TURN = 1, /* the player turns and */
    GYM_GO_TO_PLACE = 2, /* goes to the place */
    GYM_LAND = 3, /* turns until both feet are on the ground; then the counters come */
    GYM_PICK_UP = 4,
    GYM_TURN_TO_LANES = 5,
    GYM_THROW = 6,
    GYM_PLAY = 0x20, /* until one object is missed */
    GYM_SEND_LAST = 0x21,
    GYM_WAIT_LAST = 0x22,
    GYM_WAIT_END = 0x23,
    GYM_END = 0xFF,
};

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

/* GymScoreObject.state */
enum GymObjectState {
    GYM_OBJECT_FLY = 0, /* to its lane; counts when the player stands there */
    GYM_OBJECT_HELD = 1,
    GYM_OBJECT_RETURN = 2, /* thrown back */
    GYM_OBJECT_FIRST = 0x20, /* the one that starts the game: waits, then */
    GYM_OBJECT_FIRST_RISE = 0x21, /* comes to the player, and goes on with HELD */
    GYM_OBJECT_LAST_FLY = 0x40, /* the one after the miss */
    GYM_OBJECT_LAST_HELD = 0x41,
    GYM_OBJECT_LAST_PLACE = 0x42,
    GYM_OBJECT_REMOVE = 0xFF,
};

typedef struct GymScoreObject {
    /* PAD: Bytes 0x04-0x4F keep the body layout.
     * Nothing uses them after the node is cleared. Observed from creation to removal. */
    GymState *controller;
    u8 pad_04[0x4C];
    s16 state;
    s16 timer;
    s16 target_lane;
} GymScoreObject;

void update_gym_minigame(GymState *state_obj);

extern const u8 gym_empty_interaction_script[];
extern CollisionBounds gym_phase_sprite_collision_bounds;
extern s16 gym_view_reference_x;
extern char *gym_score_text_buffer_pointers[2];
extern char *gym_finish_banner_text_pointer;
void gym_object_callback(struct MenuLineBody *body, struct ObjectPosition *position, struct SpriteFrameState *sprite);

/* The player lane and the target lane both index gym_lane_positions. */
enum GymLane {
    GYM_LANE_LEFT = 0, /* Block further movement to the left */
    GYM_LANE_CENTER = 1, /* Center the player at the start and aim the last throw at this lane */
    GYM_LANE_RIGHT = 2, /* Block further movement to the right */
    GYM_LANE_COUNT = 3, /* Choose the target of a regular throw from all three lanes */
};

#endif
