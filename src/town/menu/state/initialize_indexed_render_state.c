#include "shared/game_work.h"

#include "town/menu/state.h"
#include "town/menu/target_adjustment.h"
#include "engine/object.h"
#include "sdk/libgte.h"
#include "engine/node.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "town/data.h"

/* Initializes object and render state from indexed parameter tables. */
void initialize_indexed_render_state(DoorProjectionChild *object, ObjectPosition *unused_position, SpriteFrameState *render_state)
{
    s16 *angle_entry;
    s32 *property_entry;
    s32 *property_table;
    u16 *state_entry;
    u16 *state_table;
    s16 *angle_table;
    u16 initial_state;
    s32 index;

    index = object->index;
    render_state->frame_entry = 0;
    render_state->frame_index = 0;
    render_state->frame_ticks = 0;
    render_state->source = dimmed_sprite_source;
    register_node(NODE_HEADER(object), draw_sprites_with_dimmed_copies);
    angle_table = door_projection_initial_angles;
    render_state->tpage_abr = BLEND_ADD;
    render_state->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS | SPRITE_SHADE_TEXTURE;
    angle_entry = &angle_table[index];
    object->x = rsin(*angle_entry);
    object->y = 0;
    object->z = rcos(*angle_entry);
    property_table = door_projection_color_flags;
    property_entry = &property_table[index];
    object->color_flags = *property_entry;
    state_table = door_projection_matrix_indices;
    state_entry = &state_table[index];
    initial_state = *state_entry;
    object->update = decrement_sprite_angle_y;
    object->matrix_index = initial_state;
}
