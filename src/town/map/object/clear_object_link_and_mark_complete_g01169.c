/* Clear object link and mark complete. */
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
    if (classify_object_by_spawn_flags_and_window(object, position) != 0) {
        unlink_scene_list_node(object);
        if (object->spawn_entry != 0) {
            object->spawn_entry->active = 0;
        }
        unlink_node_if_registered(object);
        NODE_MARK_REMOVE(object);
    }
}

/* Initialize object state, scale, and color, then offset and configure the object. */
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

/* Install the update handler and select mesh 30. */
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

/* Install the update handler and select mesh 30. */
void init_static_lit_mesh_30(TownObjectRecord *object, ObjectPosition *position, LitMeshSprite *mesh_sprite) {
    NODE_HEADER(object)->update_callback = update_static_object;
    init_lit_mesh_object(object, position, mesh_sprite);
    mesh_sprite->mesh_index = 30;
}

/* Install the update handler and select mesh 14. */
void init_spinning_lit_mesh_14(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    LitMeshSprite *mesh = (LitMeshSprite *)sprite;

    NODE_HEADER(object)->update_callback = update_spinning_object;
    init_lit_mesh_object(object, position, mesh);
    mesh->mesh_index = 14;
}

/* Install the update handler and select mesh 14. */
void init_static_lit_mesh_14(TownObjectRecord *object, ObjectPosition *position, LitMeshSprite *mesh_sprite) {
    NODE_HEADER(object)->update_callback = update_static_object;
    init_lit_mesh_object(object, position, mesh_sprite);
    mesh_sprite->mesh_index = 14;
}
