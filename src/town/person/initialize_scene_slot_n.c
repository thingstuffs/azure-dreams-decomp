#include "common.h"
#include "shared/sprite_frame_state.h"
#include "town/person.h"


/*
 * Registers the object in scene slot 48 using the four local setup tables and sets the context
 * halfword at offset 0x12 to 0x40.
 */
#include "town/person/object_slots.h"
#include "town/person/object.h"

void initialize_scene_slot_48(TownObjectRecord *object, ObjectPosition *unused, struct SpriteFrameState *context)
{
    register_object_slot_with_tables(object, 48, D_800D7684, D_800D7688, D_800D7654, D_800D765C);
    context->clut = 0x40;
}
