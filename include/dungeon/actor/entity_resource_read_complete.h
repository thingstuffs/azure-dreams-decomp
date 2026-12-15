#ifndef DUNGEON_ACTOR_ENTITY_RESOURCE_READ_COMPLETE_H
#define DUNGEON_ACTOR_ENTITY_RESOURCE_READ_COMPLETE_H

#include "common.h"

extern u8 entity_resource_read_complete;
/* The staged entity load's sprite resource: queue_cd_resource's handle slot (familiar summoning, the flagged
 * load phase) or begin_sprite_resource_load's staged bundle (deployment change, the replacement phase), which the
 * uploader takes. Two kinds, so the holder stays generic (ruling 36). */
extern void *loaded_entity_sprite_resource;

#endif
