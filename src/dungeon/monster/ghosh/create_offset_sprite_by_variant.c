#include "shared/object_node.h"
#include "dungeon/monster/ghosh/entries.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/dungeon_sprite_data.h"
#include "shared/slus_callbacks.h"
#include "engine/node.h"
#include "dungeon/monster/ghosh.h"
#include "slus.h"

#include "dungeon/effect/sprite/rising_entries.h"
#include "dungeon/effect/motion.h"

/* Creates a node at an offset from the origin and configures its display variant. */
/* Creates an additive sprite at the offset from origin, 5/4 size, from effect_sprite_sources if variant is 0, else
 * from rising_sprite_entries. */
void create_offset_sprite_by_variant(ObjectPosition *origin, s16 x_offset, s16 y_offset, s16 z_offset, s16 variant) {
    SpriteFrameState *setup_sub;
    SpriteFrameState *display_sub;
    ObjectNodeHeader *node;
    ObjectPosition *position;
    s32 origin_z;
    u16 x;
    u16 y;
    u16 z;

    node = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (node != 0) {
        node->update_callback = retire_finished_sprite_effect;
        register_node(node, project_sprite_chain);
        setup_sub = node->sprite;
        setup_sub->tpage_abr = BLEND_ADD;
        setup_sub->depth_bias = 6;
        setup_sub->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        position = node->position;
        position->x.v = origin->x.v;
        position->y.v = origin->y.v;
        x = position->x.w.i;
        origin_z = origin->z.v;
        position->x.w.i = x + x_offset;
        y = position->y.w.i;
        position->z.v = origin_z;
        z = position->z.w.i;
        position->y.w.i = y + y_offset;
        position->z.w.i = z + z_offset;
        display_sub = node->sprite;
        display_sub->scale_x = display_sub->scale_y = ONE * 5 / 4;
        display_sub->color.c.r = display_sub->color.c.g = display_sub->color.c.b = COLOR_NEUTRAL_LEVEL;
        if (variant == 0) {
            select_record_entry_and_value(display_sub, effect_sprite_sources, 0);
        } else {
            select_record_entry_and_value(display_sub, rising_sprite_entries, 0);
        }
    }
}
