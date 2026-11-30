/* Creation of half-scale sprites at offsets from a supplied position. */
#include "shared/object_node.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/slus_callbacks.h"
#include "engine/node.h"
#include "dungeon/effect/sprite.h"
#include "slus.h"


#include "dungeon/effect/sprite/shared_entries.h"

void update_object_and_retire_on_flags(void *body, ObjectPosition *position,
                                       SpriteFrameState *sprite);

/* Returns the union of the supplied flag word and mask. */
static __inline__ u32 set_flag_bits(u32 flags, u32 mask)
{
    return flags | mask;
}

/* Creates and initializes an object at the supplied position plus coordinate offsets. */
void create_offset_half_scale_sprite(ObjectPosition *base_pos, s32 offset_x, s32 offset_y, s32 offset_z) {
    u16 flags;
    s32 render_value;
    SpriteFrameState *render_state;
    ObjectNodeHeader *object;
    ObjectPosition *position;
    s32 base_x;
    s32 base_y;
    s32 base_z;

    object = allocate_flagged_object_node(0x212);
    if (object != 0) {
        object->update_callback = &update_object_and_retire_on_flags;
        register_node(object, project_sprite_chain);
        render_state = object->sprite;
        flags = render_state->flags;
        render_value = 0x20;
        render_state->tpage_abr = render_value;
        flags = set_flag_bits(flags, 0xC);
        render_state->flags = flags;
        render_value = 6;
        render_state->depth_bias = render_value;
        flags = set_flag_bits(flags, 2);
        render_state->flags = flags;
        position = object->position;
        base_x = (s32) base_pos->x.v;
        position->x.v = base_x;
        base_y = (s32) base_pos->y.v;
        position->y.v = base_y;
        base_z = (s32) base_pos->z.v;
        position->x.w.i = (u16) (((u16)(position->x.w.i)) + offset_x);
        position->z.v = base_z;
        position->y.w.i = (u16) (((u16)(position->y.w.i)) + offset_y);
        position->z.w.i = (u16) (((u16)(position->z.w.i)) + offset_z);
        render_state = object->sprite;
        render_state->scale_y = 0x800;
        render_state->scale_x = 0x800;
        render_state->color.c.b = 0x80;
        render_state->color.c.g = 0x80;
        render_state->color.c.r = 0x80;
        select_record_entry_and_value(render_state, shared_sprite_entries, 0);
    }
}
