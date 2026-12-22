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

/* Creates a node at an offset from the origin and configures its display variant. */
/* Creates an offset gray sprite at scale 0x1400, choosing effect_sprite_sources or rising_sprite_entries from the
 * variant. */
void create_offset_sprite_by_variant(ObjectPosition *origin, s16 x_offset, s16 y_offset, s16 z_offset, s16 variant) {
    SpriteFrameState *setup_sub;
    SpriteFrameState *display_sub;
    ObjectNodeHeader *node;
    ObjectPosition *position;
    s32 origin_z;
    u16 x;
    u16 y;
    u16 z;

    node = allocate_flagged_object_node(0x212);
    if (node != 0) {
        node->update_callback = D_80170D60;
        register_node(node, project_sprite_chain);
        setup_sub = node->sprite;
        setup_sub->tpage_abr = 0x20;
        setup_sub->depth_bias = 6;
        setup_sub->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        position = node->position;
        position->x.v = origin->x.v;
        position->y.v = origin->y.v;
        x = ((u16)(position->x.w.i));
        origin_z = origin->z.v;
        position->x.w.i = (u16)(x + x_offset);
        y = ((u16)(position->y.w.i));
        position->z.v = origin_z;
        z = ((u16)(position->z.w.i));
        position->y.w.i = (u16)(y + y_offset);
        position->z.w.i = (u16)(z + z_offset);
        display_sub = node->sprite;
        display_sub->scale_y = 0x1400;
        display_sub->scale_x = 0x1400;
        display_sub->color.c.b = 0x80;
        display_sub->color.c.g = 0x80;
        display_sub->color.c.r = 0x80;
        if (variant == 0) {
            select_record_entry_and_value(display_sub, effect_sprite_sources, 0);
        } else {
            select_record_entry_and_value(display_sub, rising_sprite_entries, 0);
        }
    }
}
