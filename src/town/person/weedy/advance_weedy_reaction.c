#include "script_symbols.h"
#include "common.h"
#include "engine/object.h"
#include "town/person/object.h"
#include "town/person.h"
#include "town/scene/object.h"

#include "town/scene/object/unlink_scene_list_node_api.h"
#include "town/scene/list_setup.h"

/* Move Weedy each call; once Weedy is off the screen, set F_act_wedy and remove Weedy from the scene. */
void advance_weedy_reaction(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    position->x.v += WORLD_UNITS(4);
    position->y.v -= 0x15555;
    if (sprite->flags & SPRITE_OFFSCREEN) {
        set_resident_bitmap_bit(F_act_wedy);
        unlink_scene_list_node(object);
        clear_object_slot_and_mark_removed(object);
    }
}
