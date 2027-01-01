#include "common.h"
#include "town/player/record.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "engine/script.h"
#include "town/person/object.h"
#include "town/person/current_transform_object_data.h"
#include "town/scene/object.h"
#include "town/player.h"
#include "town/scene/list_setup.h"

/* During a script or pending map change, remove the current transform object if the player's action is
 * invoke_object_state_callback. */
void remove_current_person_on_script(TownObjectRecord *object, ObjectPosition *unused_position,
                                     SpriteFrameState *unused_sprite) {
    TownObjectRecord *current_object;

    if (is_runtime_script_or_map_change_pending() != 0) {
        current_object = current_transform_object;
        if (current_object == object && town_player_record.action_callback == invoke_object_state_callback) {
            unlink_scene_list_node(&current_object->collider.head);
            NODE_MARK_REMOVE(current_object);
        }
    }
}
