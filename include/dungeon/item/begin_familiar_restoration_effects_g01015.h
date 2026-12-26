#include "shared/dungeon_item_entries.h"

#ifndef DUNGEON_ITEM_BEGIN_FAMILIAR_RESTORATION_EFFECTS_G01015_H
#define DUNGEON_ITEM_BEGIN_FAMILIAR_RESTORATION_EFFECTS_G01015_H
/* Begin familiar restoration effects. Shared declarations. */

#include "common.h"
#include "dungeon/item/familiar_restore_sprite_data.h"
#include "shared/record_ptrs.h"
#include "shared/entity_action_selectors.h"
#include "shared/tile_object.h"
#include "shared/entity_objects.h"
#include "shared/dungeon_status.h"
#include "shared/object_flags.h"
#include "shared/sprite_frame_state.h"
#include "shared/sprite_source.h"
#include "shared/object_node.h"
#include "engine/node/allocation.h"
#include "engine/node.h"
#include "engine/entity.h"
#include "dungeon/player/item.h"


/* The restoration sprite grows, restores both familiars, then emits an
 * orbiting ring as the color fades. */
typedef struct FamiliarRestorationBody {
    /* PAD: Bytes 0x00-0x47, 0x52-0x57 keep the body layout.
     * Nothing uses them after the node is cleared. Observed from creation to removal. */
    u8 pad_00[0x48];
    s16 orbit_radius_shift;
    s16 mode;
    s16 count;
    u16 orbit_angle;
    s16 particle_height;
    u8 pad_52[6];
    s16 angle_delta;
} FamiliarRestorationBody;

extern SpriteSourceEntry full_recovery_circle_sprite_sources[];
extern u8 full_recovery_circle_message[];
struct DungeonItemEntry;
struct DroppedObjectMotionBody;



/* Shared import declarations; data casts preserve each measured view. */


/* Functions defined in this file. */
s32 begin_familiar_restoration_effects(void);
s32 use_item_to_restore_familiars(ActorRecord *target, struct DungeonItemEntry *action_id, s16 action_type,
    struct DroppedObjectMotionBody *action_arg);
void update_familiar_restoration_effect(FamiliarRestorationBody *body, ObjectPosition *position, SpriteFrameState *sprite);
void *create_familiar_restoration_effect(s32 tile_x, s32 tile_y, s32 z);

#endif
