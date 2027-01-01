/* Create the mesh parts of a door and turn them as the door opens and closes. */
#include "shared/sprite_frame_state.h"
#include "slus.h"
#include "town/map/door/mesh_parts.h"
#include "shared/object_flags.h"
#include "town/menu/object.h"

#include "shared/object_node.h"/* Allocate an object and initialize its payload, display transform, and color. */
#include "town/menu/position_callbacks_api.h"
#include "town/menu/state_callbacks_api.h"
struct ObjectNodeHeader *create_door_display_object(struct TownObjectRecord *owner, TownSpawnEntry *spawn_entry,
                                                    ObjectPosition *origin, s32 part_index, DoorDisplayCallback update,
                                                    DoorDisplayCallback initialize) {
    ObjectNodeHeader *obj = alloc_list_node(NODE_WITH_ANIMATION | NODE_TOWN_OBJECT, &NODE_HEADER(owner)->next);
    SpriteFrameState *mesh;
    DoorDisplayBody *payload;

    if (obj == NULL) {
        return NULL;
    }
    mesh = obj->sprite;
    obj->update_callback = update;
    payload = NODE_BODY(obj);
    payload->callback = initialize;
    payload->owner = owner;
    payload->origin = origin;
    payload->part_index = part_index;
    payload->spawn_entry = spawn_entry;
    mesh->offset_x = ONE;
    mesh->scale_y = ONE;
    mesh->scale_x = ONE;
    mesh->clut = 0;
    mesh->flags = 0;
    mesh->tpage_abr = 0;
    mesh->color.c.r = g_game_work.view.tint.c.r;
    mesh->color.c.g = g_game_work.view.tint.c.g;
    mesh->color.c.b = g_game_work.view.tint.c.b;
    mesh->flags = 0;
    return obj;
}

/* Create objects with descending indices until allocation fails or index zero is reached. */
s32 create_display_object_series(struct TownObjectRecord *owner, TownSpawnEntry *spawn_entry, ObjectPosition *origin,
                                 s32 count) {
    s32 index;
    index = count;
    do {
        index -= 1;
        if (create_door_display_object(owner, spawn_entry, origin, index, &run_door_part_while_spawn_active,
                                       &init_mirrored_door_mesh_part) == NULL) {
            index += 1;
            break;
        }
    } while (index != 0);
    return index;
}

/* Marks the door part for removal once its spawn entry is inactive, else runs its callback. */
void run_door_part_while_spawn_active(DoorDisplayBody *door, ObjectPosition *position, struct LitMeshSprite *mesh) {
    TownSpawnEntry *spawn_entry;

    spawn_entry = door->spawn_entry;
    if (spawn_entry != NULL && spawn_entry->active == 0) {
        NODE_MARK_REMOVE(door);
        return;
    }
    door->callback(door, position, mesh);
}

/* Set up a door part at its origin: part 0 goes 144 to the plus X side, any other 144 to the minus X side with its
 * mesh flipped. */
void init_mirrored_door_mesh_part(DoorDisplayBody *door, ObjectPosition *position, LitMeshSprite *mesh_sprite) {
    mesh_sprite->frame_entry = NULL;
    mesh_sprite->frame_index = 0;
    mesh_sprite->frame_ticks = 0;
    register_node(NODE_HEADER(door), draw_linked_lit_meshes);
    position->x.v = door->origin->x.v;
    position->y.v = door->origin->y.v;
    position->z.v = door->origin->z.v;
    door->callback = &turn_door_part_by_signed_owner_heading;
    if (door->part_index == 0) {
        s32 mesh_index;
        mesh_index = 1;
        mesh_sprite->mesh_index = mesh_index;
        position->x.w.i += 144;
    } else {
        s32 flags = mesh_sprite->flags;
        mesh_sprite->mesh_index = 1;
        mesh_sprite->flags = flags | SPRITE_FLIP_X;
        position->x.w.i -= 144;
    }
    mesh_sprite->rotation[2] = 0;
}

/* Turn the door part's mesh by the door's present opening angle, in the opposite direction for part 0. */
void turn_door_part_by_signed_owner_heading(DoorDisplayBody *door, ObjectPosition *unused_position,
                                            struct LitMeshSprite *mesh) {
    TownObjectRecord *owner = door->owner;

    if (door->part_index != 0) {
        mesh->rotation[2] = owner->origin_heading;
        return;
    }
    mesh->rotation[2] = -owner->origin_heading;
}

/* Creates a display object with the default update (flag_inactive_object_or_run_callback) and setup
 * (init_door_mesh_to_follow_heading). */
struct ObjectNodeHeader *create_default_display_object(struct TownObjectRecord *owner, TownSpawnEntry *spawn_entry,
                                                       ObjectPosition *origin, s32 part_index) {
    return create_door_display_object(owner, spawn_entry, origin, part_index, flag_inactive_object_or_run_callback,
                                      init_door_mesh_to_follow_heading);
}
