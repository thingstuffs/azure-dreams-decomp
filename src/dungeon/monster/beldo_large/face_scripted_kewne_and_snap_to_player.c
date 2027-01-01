#include "common.h"
#include "shared/direction.h"
#include "dungeon/monster/beldo_large_data.h"
#include "shared/object_node.h"
#include "shared/entity_objects.h"
#include "dungeon/monster/beldo_large.h"
#include "dungeon/item.h"

/* Face Kewne toward the player. If integer X and Y already match, copy the player's facing.
 * Then copy the player's integer X and Y into the supplied position, keeping its fractional parts.
 */
void face_scripted_kewne_and_snap_to_player(ActorRecord *unused_actor, ObjectPosition *position,
                                            SpriteFrameState *unused_sprite) {
    ObjectNodeHeader *source_base = &scene_object_list_anchor;
    ActorRecord *source_data = NODE_BODY(source_base);
    ObjectNodeHeader *target_base = beldo_script_node;
    ActorRecord *target_data = NODE_BODY(target_base);
    s16 direction_code = get_direction_to_player(position);
    s32 direction = direction_code;

    if (direction == MAP_DIR_COINCIDENT) {
        target_data->creature.facing = source_data->creature.facing;
    } else {
        target_data->creature.facing = direction << DIRECTION_SHIFT;
    }
    position->x.w.i = view_reference_entity.x.w.i;
    position->y.w.i = view_reference_entity.y.w.i;
}
