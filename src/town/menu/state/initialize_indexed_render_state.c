#include "shared/game_work.h"

#include "town/menu/state.h"
#include "town/menu/target_adjustment.h"
#include "engine/object.h"
#include "sdk/libgte.h"
#include "engine/node.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"


extern u8 dimmed_sprite_source[];
/* Initializes object and render state from indexed parameter tables. */
void initialize_indexed_render_state(DoorProjectionChild *object, ObjectPosition *unused, SpriteFrameState *render_state)
{
    s16 *angle_entry;
    s32 *property_entry;
    s32 *property_table;
    u16 *state_entry;
    u16 *state_table;
    u8 *angle_table;
    u16 initial_state;
    s32 variant_offset;
    s32 halfword_offset;
    variant_offset = object->index;
    render_state->frame_entry = 0;
    render_state->frame_index = 0;
    render_state->frame_ticks = 0;
    render_state->source = dimmed_sprite_source;
    register_node(NODE_HEADER(object), draw_sprites_with_dimmed_copies);
    angle_table = (u8 *) door_projection_initial_angles;
    render_state->tpage_abr = 0x20;
    render_state->flags |= 0x1C;
    halfword_offset = variant_offset * 2;
    angle_entry = (s16 *) (angle_table + halfword_offset);
    object->x = rsin(*angle_entry);
    variant_offset *= 4;
    object->y = 0;
    object->z = rcos(*angle_entry);
    property_table = door_projection_color_flags;
    property_entry = (s32 *) (((u8 *) property_table) + variant_offset);
    object->color_flags = *property_entry;
    state_table = door_projection_matrix_indices;
    state_entry = (u16 *) (((u8 *) state_table) + halfword_offset);
    initial_state = *state_entry;
    object->update = decrement_sprite_angle_y;
    object->matrix_index = initial_state;
}
