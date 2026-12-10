#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "common.h"
#include "dungeon/monster/ghosh.h"
#include "dungeon/monster/ghosh/side_sprite.h"
#include "shared/slus_callbacks.h"
#include "engine/node.h"




/* Creates and initializes a sprite object offset from the first source position. */
void create_sprite_beside_actor(void) {
    ObjectPosition *source_pos;
    ObjectNodeHeader *obj;
    GhoshSideSpriteBody *body;
    ObjectPosition *position;
    SpriteFrameState *sprite;

    source_pos = ghosh_actor_node->position;
    obj = allocate_flagged_object_node(0x212);
    if (obj != 0) {
        obj->update_callback = D_8016E300;
        register_node(obj, project_sprite_chain);
        position = obj->position;
        position->x.v = source_pos->x.v + (s32)0xFFC00000;
        position->y.v = source_pos->y.v;
        position->z.v = source_pos->z.v;
        sprite = obj->sprite;
        sprite->scale_y = 0x1000;
        sprite->scale_x = 0x1000;
        sprite->color.c.b = 0x80;
        sprite->color.c.g = 0x80;
        sprite->color.c.r = 0x80;
        body = NODE_BODY(obj);
        body->sprite_data = ghosh_sprite_payload_template;
        sprite->source = &body->sprite_data;
        ghosh_side_sprite_node = obj;
    }
}
