#ifndef DUNGEON_MONSTER_VIPER_ATTACK_TRAIL_H
#define DUNGEON_MONSTER_VIPER_ATTACK_TRAIL_H

#include "dungeon/effect/particle.h"

typedef struct {
    ViperTrailWave item[3];
} ViperTrailWaveTable;

extern ViperTrailWaveTable viper_attack_trail_vertical_waves;
extern ViperTrailWaveTable viper_attack_trail_horizontal_waves;

#endif
