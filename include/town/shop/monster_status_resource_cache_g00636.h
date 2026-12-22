#ifndef TOWN_SHOP_MONSTER_STATUS_RESOURCE_CACHE_G00636_H
#define TOWN_SHOP_MONSTER_STATUS_RESOURCE_CACHE_G00636_H
/* Initialize and refresh monster status resource cache: shared declarations. */

#include "town/shop/object.h"
#include "shared/sprite_part_command.h"
#include "common.h"
#include "shared/resident_resources.h"
#include "engine/entity.h"
#include "sdk/libgpu.h"




#include "engine/resource.h"
extern void *bzero(void *dst, s32 size);
extern s32 Control_CD(s32 event_code, void *event_data, void *payload);
#include "slus/display_resource_cache_keys_data.h"


/* Functions defined in this file. */
void fill_cd_read_descriptor(s32 mode, s32 value_base, MonsterStatusCdDescriptor *descriptor, s32 data_base);
s32 get_monster_status_species_code(ActorRecord *actor);
void set_monster_status_cd_read_target(ShopFirstCallbackObject *status);
void clear_monster_status_texture(SpritePartCommand *texture);

#endif
