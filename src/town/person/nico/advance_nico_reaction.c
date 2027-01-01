#include "script_symbols.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "engine/object.h"
#include "town/person.h"
#include "town/person/object.h"
#include "town/scene/object.h"

#include "town/system/collision/unlink_scene_list_node.h"
#include "town/scene/list_setup.h"

/* Move Nico each call; once Nico is off the screen, set F_act_niko and remove Nico from the scene. */
void update_nico_reaction(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    position->x.v += WORLD_UNITS(4);
    position->y.v += 0x15555;
    if (sprite->flags & SPRITE_OFFSCREEN) {
        set_resident_bitmap_bit(F_act_niko);
        unlink_scene_list_node(&object->collider.head);
        clear_object_slot_and_mark_removed(object);
    }
}
