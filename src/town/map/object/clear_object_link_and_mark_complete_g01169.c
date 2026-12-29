/* Set up static and spinning lit meshes and retire objects rejected by the spawn or window checks. */
#include "town/map/object/clear_object_link_and_mark_complete_g01169.h"
#include "slus.h"
#include "shared/object_flags.h"
#include "town/map/object.h"
#include "town/scene.h"
#include "town/scene/object.h"
#include "shared/sprite_frame_state.h"

/* Retires the object when the bounds check says so: unlinks it, clears its spawn entry's active byte and marks it for
 * removal. */
void retire_object_when_out_of_bounds(TownObjectRecord *object, ObjectPosition *position) {
    if (classify_object_by_spawn_flags_and_window(object, position) != TOWN_BOUNDS_KEEP) {
        unlink_scene_list_node(object);
        if (object->spawn_entry != 0) {
            object->spawn_entry->active = 0;
        }
        unlink_node_if_registered(object);
        NODE_MARK_REMOVE(object);
    }
}

/* Register a unit-scale lit mesh with the view tint, lower it 32 units and set up a mode 3 collider. */
void init_lit_mesh_object(TownObjectRecord *object, ObjectPosition *position, LitMeshSprite *sprite) {
    register_node(NODE_HEADER(object), draw_linked_lit_meshes);

    sprite->clut = 0;
    sprite->flags = 0;
    sprite->tpage_abr = 0;
    sprite->rotation[0] = 0;
    sprite->rotation[1] = 0;
    sprite->rotation[2] = 0;
    sprite->frame_entry = 0;
    sprite->frame_index = 0;
    sprite->frame_ticks = 0;
    sprite->scale[0] = ONE;
    sprite->scale[1] = ONE;
    sprite->scale[2] = ONE;
    sprite->color.c.r = g_game_work.view.tint.parts.r;
    sprite->color.c.g = g_game_work.view.tint.parts.g;
    sprite->color.c.b = g_game_work.view.tint.parts.b;
    position->z.v += WORLD_UNITS(32);

    init_scene_node_mode_3(&object->collider.head, position, town_lit_mesh_collision_bounds);
}

/* Turn the object's sprite a little about Z each call and retire the object when it is out of bounds. */
void update_spinning_object(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    u16 *angle = &sprite->angle_z;
    s32 raw_angle;
    retire_object_when_out_of_bounds(object, position);
    *angle += 0x20;
    raw_angle = *angle;
    *angle = raw_angle & ANGLE_MASK;
}

/* Set up mesh 30 to turn by 0x20 about Z each update and run the retirement check. */
void init_spinning_lit_mesh_30(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    LitMeshSprite *mesh = (LitMeshSprite *)sprite;

    NODE_HEADER(object)->update_callback = update_spinning_object;
    init_lit_mesh_object(object, position, mesh);
    mesh->mesh_index = 30;
}

/* Forward the object and value to retire_object_when_out_of_bounds. */
void update_static_object(TownObjectRecord *object, ObjectPosition *position) {
    retire_object_when_out_of_bounds(object, position);
}

/* Set up mesh 30 with only the retirement check on each update. */
void init_static_lit_mesh_30(TownObjectRecord *object, ObjectPosition *position, LitMeshSprite *mesh_sprite) {
    NODE_HEADER(object)->update_callback = update_static_object;
    init_lit_mesh_object(object, position, mesh_sprite);
    mesh_sprite->mesh_index = 30;
}

/* Set up mesh 14 to turn by 0x20 about Z each update and run the retirement check. */
void init_spinning_lit_mesh_14(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    LitMeshSprite *mesh = (LitMeshSprite *)sprite;

    NODE_HEADER(object)->update_callback = update_spinning_object;
    init_lit_mesh_object(object, position, mesh);
    mesh->mesh_index = 14;
}

/* Set up mesh 14 with only the retirement check on each update. */
void init_static_lit_mesh_14(TownObjectRecord *object, ObjectPosition *position, LitMeshSprite *mesh_sprite) {
    NODE_HEADER(object)->update_callback = update_static_object;
    init_lit_mesh_object(object, position, mesh_sprite);
    mesh_sprite->mesh_index = 14;
}
