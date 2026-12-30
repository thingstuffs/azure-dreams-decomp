#include "town/person/object.h"
#include "common.h"
#include "town/person/object/set_direction_animations.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_index_slots.h"
#include "town/scene.h"

void start_owner_dumpling_spawn_countdown(TownObjectRecord *object, struct ObjectPosition *unused_position,
                                          struct SpriteFrameState *sprite) {
    set_direction_animations(object, sprite, countdown_expiry_entry_group);
    object_index_slots[object->slot].motion_id = 0;
    object->handler = add_following_sprite_on_timeout;
    object->timer = 5;
}
