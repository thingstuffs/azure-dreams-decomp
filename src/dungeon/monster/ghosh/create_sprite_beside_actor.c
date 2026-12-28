#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "common.h"
#include "dungeon/monster/ghosh.h"
#include "dungeon/monster/ghosh/side_sprite.h"
#include "shared/slus_callbacks.h"
#include "engine/node.h"




/* Creates a sprite one tile from Ghosh in the -X direction, which rises in timed stages, and stores it in
 * ghosh_side_sprite_node. */
void create_sprite_beside_actor(void) {
    ObjectPosition *source_pos;
    ObjectNodeHeader *obj;
    GhoshSideSpriteBody *body;
    ObjectPosition *position;
    SpriteFrameState *sprite;

    source_pos = ghosh_actor_node->position;
    obj = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (obj != 0) {
        obj->update_callback = raise_ghosh_side_sprite_in_stages;
        register_node(obj, project_sprite_chain);
        position = obj->position;
        position->x.v = source_pos->x.v + 0xFFC00000;
        position->y.v = source_pos->y.v;
        position->z.v = source_pos->z.v;
        sprite = obj->sprite;
        sprite->scale_x = sprite->scale_y = ONE;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
        body = NODE_BODY(obj);
        body->sprite_data = ghosh_sprite_payload_template;
        sprite->source = &body->sprite_data;
        ghosh_side_sprite_node = obj;
    }
}
