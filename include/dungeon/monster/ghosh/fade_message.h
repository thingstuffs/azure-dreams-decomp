#ifndef DUNGEON_MONSTER_GHOSH_FADE_MESSAGE_H
#define DUNGEON_MONSTER_GHOSH_FADE_MESSAGE_H
#include "shared/sprite_part_command.h"

#include "common.h"
#include "dungeon/monster/ghosh.h"

/* create_fade_message_effect copies the sprite template and installs fade_scene_for_message to dim the scene, hold
 * the banner and restore the tint. */
typedef struct GhoshFadeMessageBody {
    u8 pad_00[0x12];
    u16 state;
    u8 pad_14[6];
    u16 timer;
    u8 pad_1C[0x10];
    SpritePartTexture sprite_data;
} GhoshFadeMessageBody;

#endif
