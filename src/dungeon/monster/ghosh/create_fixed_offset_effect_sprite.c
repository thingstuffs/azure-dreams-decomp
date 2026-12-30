#include "shared/object_node.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/dungeon_sprite_data.h"
#include "shared/slus_callbacks.h"
#include "dungeon/monster/ghosh.h"
#include "engine/node.h"
#include "slus.h"
#include "dungeon/effect/motion.h"

/* Creates an additive effect sprite at five quarters size, offset 24 units along X and 16 units above the given
 * origin. */
void create_fixed_offset_effect_sprite(ActorRecord *unused_actor, ObjectPosition *origin,
                                       SpriteFrameState *unused_sprite) {
    ObjectNodeHeader *node;
    SpriteFrameState *sprite;
    ObjectPosition *position;
    SpriteFrameState *sprite_alias;

    node = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (node != NULL) {
        node->update_callback = &retire_finished_sprite_effect;
        register_node(node, project_sprite_chain);
        sprite = node->sprite;
        sprite->tpage_abr = BLEND_ADD;
        sprite->depth_bias = 6;
        sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        position = node->position;
        position->x.v = origin->x.v + 0x180000;
        position->y.v = origin->y.v;
        position->z.v = origin->z.v + (-0x100000);
        sprite_alias = node->sprite;
        sprite_alias->scale_x = sprite_alias->scale_y = ONE * 5 / 4;
        sprite_alias->color.c.r = sprite_alias->color.c.g = sprite_alias->color.c.b = COLOR_NEUTRAL_LEVEL;
        select_record_entry_and_value(sprite_alias, effect_sprite_sources, EFFECT_SPRITE_DEFAULT);
    }
}
