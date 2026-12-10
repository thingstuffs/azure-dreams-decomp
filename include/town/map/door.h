#ifndef MODULES_TOWN_DOOR_H
#define MODULES_TOWN_DOOR_H
#include "engine/scene.h"
#include "shared/sound_state.h"
#include "town/scene/collision.h"
#include "town/menu/motion.h"
#include "town/map/object_setup.h"
#include "shared/sprite_frame_state.h"
#include "town/menu.h"


#include "common.h"
#include "m2c_compat.h"
#include "records/Rec_func_800A0668_arg0.h"
#include "shared/object_flags.h"
#include "shared/runtime_dispatch.h"
#include "shared/sys_flags.h"
#include "town/shop.h"
#include "shared/town_object.h"
#include "shared/entity.h"
struct InputRecord;

typedef struct Node {
    struct Node *next;
    u8 pad_04[0xC];
    s32 update_callback;
    u8 pad_14[0xA];
    u16 flags;
} Node;

typedef struct {
    Node *head;
    s32 pad[2];
} ListHead;


s32 check_door_status_inverted(TownObjectRecord *door);

void check_door_entry_and_open(TownObjectRecord *entity, TownObjectRecord *collision_body, ObjectPosition *position);

#include "engine/node.h"
#include "town/menu/object.h"
#include "town/player/object.h"
s32 count_used_item_slots(void);
void set_player_block_value(s32 value);
void sound_set_cd_cue_parameters(s32 value0, s32 value1, s32 value2, s32 value3);
extern void clear_resident_bit_patterns(void);
#include "engine/object.h"
extern void sync_resident_flag_pairs(void);

extern CollisionBounds town_door_collision_bounds;
extern ListHead active_node_list_head;
extern s32 dungeon_entrance_door_key;
extern DoorTransitionEffect door_transition_state;
#include "shared/dungeon_floor.h"
#include "slus.h"



#endif
