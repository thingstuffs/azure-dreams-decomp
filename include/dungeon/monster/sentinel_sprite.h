#ifndef DUNGEON_MONSTER_SENTINEL_SPRITE_H
#define DUNGEON_MONSTER_SENTINEL_SPRITE_H

#include "shared/object_node.h"
#include "dungeon/effect/sprite/sentinel_sprite_body.h"

/* Monster actions retain the node while the update callback receives its body. */
typedef struct SentinelSpriteNode {
    ObjectNodeHeader header;
    SentinelSpriteEffectBody body;
} SentinelSpriteNode;

#endif
