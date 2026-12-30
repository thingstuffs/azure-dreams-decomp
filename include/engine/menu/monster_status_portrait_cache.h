#ifndef ENGINE_MENU_MONSTER_STATUS_PORTRAIT_CACHE_H
#define ENGINE_MENU_MONSTER_STATUS_PORTRAIT_CACHE_H
/* Reload a slot's picture when its cached species or palette changes. */

#include "town/shop/object.h"
#include "shared/sprite_part_command.h"
#include "common.h"
#include "shared/resident_resources.h"
#include "engine/entity.h"
#include "sdk/libgpu.h"




#include "engine/resource.h"
#include "engine/cd/cd_command_queue.h"
#include "slus/display_resource_cache_keys_data.h"
#include "sdk/memory.h"


/* Address of the RAM that receives the picture and the palettes of the monster shown on the status panel. */
#define STATUS_PICTURE_ADDRESS 0x8002B800

void fill_cd_read_descriptor(s32 mode, s32 species_code, CdReadCommand *descriptor, s32 data_base);
s32 get_monster_status_species_code(ActorRecord *actor);
void set_monster_status_cd_read_target(ShopFirstCallbackObject *status);
void clear_monster_status_texture(SpritePartCommand *texture);

#endif
