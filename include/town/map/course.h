#ifndef TOWN_MAP_COURSE_H
#define TOWN_MAP_COURSE_H

#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/minigame_body.h"
#include "town/minigame/keima.h"

/* Node body installed by init_minigame_player_actor. This is a
 * course callback record, separate from the stat-bearing ActorRecord. */
typedef struct TownCourseActor {
    u8 pad_00[8];
    s16 state;
    u8 pad_0A[6];
    KeimaHalf facing;
    s16 sprite_direction;
    u8 pad_14[4];
    s16 unk_18;
    u8 pad_1A[2];
    u8 *direction_frames;
    u8 pad_20[0x28];
    s32 speed;
    s32 flags;
    MinigameProgressPair16 progress;
    KeimaState *course; /* the race-track owner (initialize_race_track_interface stores it) */
    s32 impulse_x;
    s32 impulse_y;
} TownCourseActor;

void init_minigame_player_actor(TownCourseActor *object_data, struct ObjectPosition *unused_position, SpriteFrameState *render_data);
void update_player_minigame_motion(TownCourseActor *actor, ObjectPosition *motion, SpriteFrameState *sprite);

#endif
