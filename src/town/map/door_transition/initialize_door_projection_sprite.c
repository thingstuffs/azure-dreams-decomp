#include "shared/game_work.h"

#include "town/menu/state.h"
#include "town/menu/target_adjustment.h"
#include "engine/object.h"
#include "sdk/libgte.h"
#include "engine/node.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "town/data.h"

/* Sets up a door transition child: a translucent additive sprite placed and colored by its index. */
void init_door_projection_sprite(DoorProjectionChild *object, ObjectPosition *unused_position,
                                 SpriteFrameState *sprite) {
    u16 matrix_index;
    s32 index;

    index = object->index;
    sprite->frame_entry = NULL;
    sprite->frame_index = 0;
    sprite->frame_ticks = 0;
    sprite->source = dimmed_sprite_source;
    register_node(NODE_HEADER(object), draw_sprites_with_dimmed_copies);
    sprite->tpage_abr = BLEND_ADD;
    sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS | SPRITE_SHADE_TEXTURE;
    object->x = rsin(door_projection_initial_angles[index]);
    object->y = 0;
    object->z = rcos(door_projection_initial_angles[index]);
    object->color_flags = door_projection_color_flags[index];
    matrix_index = door_projection_matrix_indices[index];
    object->update = decrement_sprite_angle_y;
    object->use_second_matrix = matrix_index;
}
