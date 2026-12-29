#ifndef DUNGEON_MONSTER_DRAGON_TRANSITION_EFFECT_H
#define DUNGEON_MONSTER_DRAGON_TRANSITION_EFFECT_H

#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"

/* Return values of try_monster_attack and the matching monster attack checks. */
enum MonsterAttackResult {
    MONSTER_ATTACK_DEFERRED = -1, /* Wait while the turn, actor or action slot is busy */
    MONSTER_ATTACK_REJECTED = 0, /* Let the caller use its fallback when no suitable target is in reach */
    MONSTER_ATTACK_STARTED = 1, /* Report that the actor has committed to the selected attack or special action */
};

#endif
