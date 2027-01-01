#include "town/menu.h"
#include "common.h"
#include "engine/node/registration.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "shared/town_object.h"
#include "town/player/state_fields.h"
#include "slus.h"
#include "town/system/collision/unlink_scene_list_node.h"
#include "town/person.h"
#include "town/scene/object.h"
#include "town/person/object.h"
#include "engine/node.h"
#include "town/scene/list_setup.h"

/* Updates a person: removes it once its spawn flag or the window rules it out, else runs its state and sets its
 * animation and mirroring by heading. */
void update_person_object(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    s32 direction_index;
    TownSpawnEntry *spawn_entry;

    if (classify_object_by_spawn_flags_and_window(object, position) != TOWN_BOUNDS_KEEP) {
        unlink_scene_list_node(&object->collider.head);
        spawn_entry = object->spawn_entry;
        if (spawn_entry != NULL) {
            spawn_entry->active = 0;
        }
        unlink_node_if_registered(object);
        NODE_MARK_REMOVE(object);
        return;
    }
    clamp_moving_object_to_bounds(position);
    object->state_callback(object, object, position, sprite);
    if (!(NODE_HEADER(object)->flags & NODE_REMOVE)) {
        direction_index = quantize_heading_to_sector(object->heading, object->direction_count);
        if (object->direction_index != direction_index) {
            select_record_entry_and_value(sprite, object->direction_animations[direction_index].frames,
                                          sprite->frame_index);
            object->direction_index = direction_index;
        }

        if (check_heading_needs_sprite_flip(object->heading, object->direction_count) != 0) {
            sprite->flags |= SPRITE_FLIP_X;
        } else {
            sprite->flags &= ~SPRITE_FLIP_X;
        }
        advance_sprite_animation_and_textures(sprite);
    }
}
