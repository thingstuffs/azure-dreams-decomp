/* Kewne runs the direct handler if present, then calls the table entry for the resulting action ID. */
#ifndef DUNGEON_MONSTER_KEWNE_FRAMES_H
#define DUNGEON_MONSTER_KEWNE_FRAMES_H

#include "common.h"
#include "shared/entity.h"

extern u8 kewne_sleep_direction_frames[];
extern u8 kewne_wake_direction_frames[];

extern u8 kewne_frame_set[9];
extern u8 kewne_ellipse_attack_start_direction_frames[];

extern ActorActionHandler kewne_callbacks[]; /* by ActorRecord.action_id, which reaches KEWNE_STATE_IDLE_TURN */

#endif
