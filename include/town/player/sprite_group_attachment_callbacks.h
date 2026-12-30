#ifndef TOWN_PLAYER_SPRITE_GROUP_ATTACHMENT_CALLBACKS_H
#define TOWN_PLAYER_SPRITE_GROUP_ATTACHMENT_CALLBACKS_H
/* The group setters install the callback on sprite commands with flag 0x20, then clear
 * pending_sprite_part_commands[0]. */

#include "common.h"
#include "shared/tile_object.h"
#include "engine/texture/sprite_part_list.h"
#include "shared/sprite_part_command.h"
#include "town/scene/resource_request_data.h"

extern SpritePartCommand *pending_sprite_part_commands[3];

AnimationFrameEntry *get_player_sprite_group_entries(s32 index);
void set_flagged_sprite_part_callbacks(AnimationFrameEntry *records, SpritePartCallback callback);
#include "town/player.h"

#endif
