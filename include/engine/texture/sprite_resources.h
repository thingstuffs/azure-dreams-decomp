#ifndef ENGINE_TEXTURE_SPRITE_RESOURCES_H
#define ENGINE_TEXTURE_SPRITE_RESOURCES_H

#include "common.h"
#include "engine/texture/sprite_part_list.h"

SpriteBundle *register_and_upload_sprite_resource(s32 object_type, SpriteBundle *bundle);
SpriteBundle *register_and_upload_three_slot_sprite_resource(s32 type_id, SpriteBundle *bundle);

#endif
