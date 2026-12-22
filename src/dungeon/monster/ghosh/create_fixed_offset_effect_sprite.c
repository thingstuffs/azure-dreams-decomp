#include "shared/object_node.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/dungeon_sprite_data.h"
#include "shared/slus_callbacks.h"
#include "dungeon/monster/ghosh.h"
#include "engine/node.h"
#include "slus.h"

/* Creates and configures a node at a fixed offset from the given position. */
void create_fixed_offset_effect_sprite(ActorRecord *unused, ObjectPosition *origin, SpriteFrameState *unused_sprite) {
    ObjectNodeHeader *node;
    SpriteFrameState *node_sub;
    ObjectPosition *position;
    SpriteFrameState *display_sub;

    node = allocate_flagged_object_node(0x212);
    if (node != 0) {
        node->update_callback = &func_80170D60;
        register_node(node, project_sprite_chain);
        node_sub = node->sprite;
        node_sub->tpage_abr = 0x20;
        node_sub->depth_bias = 6;
        node_sub->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        position = node->position;
        position->x.v = origin->x.v + 0x180000;
        position->y.v = origin->y.v;
        position->z.v = origin->z.v + 0xFFF00000;
        display_sub = node->sprite;
        display_sub->scale_y = 0x1400;
        display_sub->scale_x = 0x1400;
        display_sub->color.c.b = 0x80;
        display_sub->color.c.g = 0x80;
        display_sub->color.c.r = 0x80;
        select_record_entry_and_value(display_sub, effect_sprite_sources, 0);
    }
}
