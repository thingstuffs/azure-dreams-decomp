#ifndef DUNGEON_MONSTER_GHOSH_SIDE_SPRITE_H
#define DUNGEON_MONSTER_GHOSH_SIDE_SPRITE_H
#include "shared/sprite_part_command.h"

#include "common.h"
#include "dungeon/monster/ghosh.h"

enum GhoshSideStage {
    GHOSH_SIDE_WAIT_FOR_SCRIPT = 0,
    GHOSH_SIDE_RISE_FAST = 1,
    GHOSH_SIDE_RISE_SLOW = 2,
};

/* create_sprite_beside_actor fills this body and installs
 * raise_ghosh_side_sprite_in_stages, which raises the sprite in two timed stages
 * and then removes it; the sprite's source is the copied template. */
typedef struct GhoshSideSpriteBody {
    u8 pad_00[0x12];
    s16 stage;
    u8 pad_14[6];
    s16 timer;
    u8 pad_1C[0x10];
    SpritePartTexture sprite_data;
} GhoshSideSpriteBody;

void raise_ghosh_side_sprite_in_stages(GhoshSideSpriteBody *entity, ObjectPosition *position,
                                       SpriteFrameState *unused_sprite);

#endif
