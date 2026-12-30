#ifndef TOWN_MAP_DOOR_ENTRY_AND_TRANSITIONS_H
#define TOWN_MAP_DOOR_ENTRY_AND_TRANSITIONS_H
#include "engine/scene.h"
#include "shared/sound_state.h"
#include "town/scene/collision.h"
#include "town/menu/motion.h"
#include "town/map/object_setup.h"
#include "shared/sprite_frame_state.h"
#include "town/menu.h"


#include "common.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "shared/runtime_dispatch.h"
#include "shared/sys_flags.h"
#include "town/shop.h"
#include "shared/town_object.h"
#include "shared/entity.h"
struct InputRecord;

s32 check_door_status_inverted(TownObjectRecord *door);

void check_door_entry_and_open(TownObjectRecord *entity, TownObjectRecord *collision_body, ObjectPosition *position);

#include "engine/node.h"
#include "town/menu/object.h"
#include "town/player/object.h"
s32 count_used_item_slots(void);
void face_player_heading_and_run_script(s32 heading);
extern void clear_resident_bit_patterns(void);
#include "engine/object.h"
extern void sync_resident_flag_pairs(void);

extern CollisionBounds town_door_collision_bounds;
extern struct InputRecord dungeon_entrance_map_change;
extern DoorTransitionEffect door_transition_state;
#include "shared/dungeon_floor.h"
#include "slus.h"



#endif
