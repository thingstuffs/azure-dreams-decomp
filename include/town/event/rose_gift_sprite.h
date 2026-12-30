#ifndef TOWN_EVENT_ROSE_GIFT_SPRITE_H
#define TOWN_EVENT_ROSE_GIFT_SPRITE_H

#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/entity.h"
#include "shared/slus_callbacks.h"
#include "shared/dungeon_effect_views.h"
#include "shared/object_index_slots.h"
#include "shared/object_flags.h"
#include "sdk/libgte.h"

struct IntVector3;

#include "engine/node.h"

void present_flower_set(s32 slot);
struct TownObjectRecord;
void update_linked_part_position(struct TownObjectRecord *part, ObjectPosition *position,
                                 SpriteFrameState *unused_sprite);

#endif
