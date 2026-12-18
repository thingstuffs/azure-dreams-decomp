#include "common.h"
#include "town/person/object_setup.h"
#include "shared/sprite_frame_state.h"
#include "town/event/object_setup.h"
#include "town/scene/list_setup.h"
#include "records/Rec_D_800CFCB4.h"
#include "slus.h"
#include "town/person/object.h"
#include "town/event/state.h"
struct Dst;
struct Elem;
#include "town/data.h"


/* Initialize the object's sprite and behavior, then set its state bytes. */
void initialize_object_sprite(TownObjectRecord *object, ObjectPosition *context, SpriteFrameState *sprite) {
    select_record_entry_and_value(sprite, &common_object_sprite_sources, 0);
    init_scene_list_node(object, context, &common_object_bounds);
    initialize_optional_object_state(object, context, sprite, common_object_state_handlers);
    object->item_kind = 0xD;
    object->item_subtype = 7;
}
