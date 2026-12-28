#ifndef SHARED_ENTITY_OBJECTS_H
#define SHARED_ENTITY_OBJECTS_H

#include "shared/entity.h"

/* view_reference_entity: the position record of the player, used by dungeon and town. Setup clears it with six words
 * and makes it the ObjectNodeHeader.position of the static player node. It is an ObjectPosition: x, y and z are 16.16
 * words, read whole and as integer halves, and the camera position is loaded from them. */
extern ObjectPosition view_reference_entity;

#endif
