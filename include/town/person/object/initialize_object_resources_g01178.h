#ifndef TOWN_PERSON_OBJECT_INITIALIZE_OBJECT_RESOURCES_G01178_H
#define TOWN_PERSON_OBJECT_INITIALIZE_OBJECT_RESOURCES_G01178_H
struct TownObjectRecord;
/* Initialize object resources. Shared declarations. */
/* Original-file evidence: inferred (adjacency/recipe/locality), inferred-weak - CL:town/func_800C7AB4. */

#include "common.h"
#include "shared/entity_objects.h"
#include "m2c_compat.h"
#include "shared/entity.h"
#include "records/Rec_D_80100D98.h"
#include "shared/vector.h"
#include "shared/object_index_slots.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"

#ifndef NULL
#define NULL 0
#endif

/* ((S_800C4F6C_5 *)arg0)->unk_80 in initialize_camera_chase_object */
/* arg1 in initialize_camera_chase_object */


/* extern */
/* extern */
extern M2C_UNK camera_chase_heading_entries;
extern M2C_UNK camera_chase_animation_lists;
extern M2C_UNK camera_chase_descriptor;
extern M2C_UNK camera_chase_state_handlers;
extern M2C_UNK camera_chase_script_action_handlers;
extern Rec_D_80100D98 town_position_reference_state;
extern IntVector3 camera_chase_override_target;
extern void D_800C5100(struct TownObjectRecord *, struct ObjectPosition *, struct SpriteFrameState *);
/* object in create_gray_sprite_user_object */
extern s32 register_node(); /* Unprototyped: two, three or four arguments; retail reads only the node and draw key. */
extern u8 D_800345B8[];
extern u8 D_800C52D0[];
extern u8 dimmed_sprite_source[];

/* Shared import declarations; data casts preserve each measured view. */
#include "town/person/object_setup.h"
#include "town/person.h"
#include "shared/town_object.h"

/* Functions defined in this translation unit. */

#endif
