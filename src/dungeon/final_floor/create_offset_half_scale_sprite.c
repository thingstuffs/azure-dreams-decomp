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

#include "dungeon/effect/sprite/node_update_callbacks.h"

/* Returns the union of the supplied flag word and mask. */
static __inline__ u32 set_flag_bits(u32 flags, u32 mask) {
    return flags | mask;
}

/* Create a half-size, vertically flipped additive sprite at the offset position. It rises until its animation
 * finishes. */
void create_offset_half_scale_sprite(ObjectPosition *base_pos, s16 offset_x, s16 offset_y, s16 offset_z) {
    u16 flags;
    s32 blend_or_depth;
    SpriteFrameState *render_state;
    ObjectNodeHeader *object;
    ObjectPosition *position;
    s32 base_z;

    object = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (object != NULL) {
        object->update_callback = &raise_sprite_until_animation_finishes;
        register_node(object, project_sprite_chain);
        render_state = object->sprite;
        flags = render_state->flags;
        blend_or_depth = BLEND_ADD;
        render_state->tpage_abr = blend_or_depth;
        flags = set_flag_bits(flags, SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);
        render_state->flags = flags;
        blend_or_depth = 6;
        render_state->depth_bias = blend_or_depth;
        flags = set_flag_bits(flags, SPRITE_FLIP_Y);
        render_state->flags = flags;
        position = object->position;
        position->x.v = base_pos->x.v;
        position->y.v = base_pos->y.v;
        base_z = base_pos->z.v;
        position->x.w.i += offset_x;
        position->z.v = base_z;
        position->y.w.i += offset_y;
        position->z.w.i += offset_z;
        render_state = object->sprite;
        render_state->scale_x = render_state->scale_y = ONE / 2;
        render_state->color.c.r = render_state->color.c.g = render_state->color.c.b = COLOR_NEUTRAL_LEVEL;
        select_record_entry_and_value(render_state, shared_sprite_entries, 0);
    }
}
