#ifndef DUNGEON_MONSTER_SENTINEL_SPRITE_H
#define DUNGEON_MONSTER_SENTINEL_SPRITE_H

#include "shared/object_node.h"
#include "dungeon/effect/sprite/sentinel_sprite_body.h"

/* Monster actions retain the node while the update callback receives its body. */
typedef struct SentinelSpriteNode {
    /* PAD: The header of the node, then the body; the unused bytes are those of SentinelSpriteEffectBody. */
    ObjectNodeHeader header;
    SentinelSpriteEffectBody body;
} SentinelSpriteNode;

#endif
