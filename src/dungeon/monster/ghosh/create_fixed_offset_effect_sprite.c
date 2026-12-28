#include "shared/object_node.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/dungeon_sprite_data.h"
#include "shared/slus_callbacks.h"
#include "dungeon/monster/ghosh.h"
#include "engine/node.h"
#include "slus.h"

/* Creates an additive effect sprite at five quarters size, offset 24 units along X and 16 units above the given
 * origin. */
void create_fixed_offset_effect_sprite(ActorRecord *unused_actor, ObjectPosition *origin, SpriteFrameState *unused_sprite) {
    ObjectNodeHeader *node;
    SpriteFrameState *node_sub;
    ObjectPosition *position;
    SpriteFrameState *display_sub;

    node = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (node != 0) {
        node->update_callback = &func_80170D60;
        register_node(node, project_sprite_chain);
        node_sub = node->sprite;
        node_sub->tpage_abr = BLEND_ADD;
        node_sub->depth_bias = 6;
        node_sub->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        position = node->position;
        position->x.v = origin->x.v + 0x180000;
        position->y.v = origin->y.v;
        position->z.v = origin->z.v + (-0x100000);
        display_sub = node->sprite;
        display_sub->scale_x = display_sub->scale_y = ONE * 5 / 4;
        display_sub->color.c.r = display_sub->color.c.g = display_sub->color.c.b = COLOR_NEUTRAL_LEVEL;
        select_record_entry_and_value(display_sub, effect_sprite_sources, 0);
    }
}
