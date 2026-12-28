#include "common.h"
#include "dungeon/monster/beldo_large_data.h"
#include "shared/object_node.h"
#include "shared/entity_objects.h"
#include "dungeon/monster/beldo_large.h"

/* Sparse views for fields not covered by the existing record types. */







/*
 * Faces the linked Beldo actor toward the record's octant, copies the player's facing when
 * coincident, and restores X/Y.
 */
void face_scripted_kewne_and_snap_to_player(ActorRecord *unused_actor, ObjectPosition *position, SpriteFrameState *unused_sprite) {
    ObjectNodeHeader *source_base = &scene_object_list_anchor;
    ActorRecord *source_data = NODE_BODY(source_base);
    ObjectNodeHeader *target_base = beldo_script_node;
    ActorRecord *target_data = NODE_BODY(target_base);
    s16 raw_value = func_8016F428(position);
    s32 decoded_value = raw_value;

    if (decoded_value == 9) {
        target_data->creature.facing = source_data->creature.facing;
    } else {
        target_data->creature.facing = decoded_value << 9;
    }
    position->x.w.i = view_reference_entity.x.w.i;
    position->y.w.i = view_reference_entity.y.w.i;
}
