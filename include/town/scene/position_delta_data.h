#ifndef TOWN_SCENE_POSITION_DELTA_DATA_H
#define TOWN_SCENE_POSITION_DELTA_DATA_H

#include "shared/vector.h"

/* Steps in x and y to the right and to the left: (28, -60), (-28, -60), (58, -12), (-58, -12). */
extern SignedPair16 home_step_deltas[4];
/* The short steps that belong to them: (10, -30) and (-10, -30), twice. */
extern SignedPair16 home_short_step_deltas[4];

#endif
