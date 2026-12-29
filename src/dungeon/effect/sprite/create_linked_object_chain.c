#include "shared/sprite_frame_state.h"
#include "dungeon/effect/sprite.h"
#include "dungeon/effect/sprite/linked_object_chain.h"
#include "shared/entity.h"
#include "common.h"
#include "shared/object_node.h"
#include "shared/object_flags.h"
#include "engine/node.h"
#include "engine/scene.h"
#include "shared/direction.h"

enum { LINKED_CHAIN_NODE_COUNT = 18 };





/* Creates 18 linked sprites at the given position, a quarter turn past the angle; removes them all if one cannot be
 * made. */
void *create_linked_object_chain(s16 x, s16 y, s16 z, s16 angle)
{
    ObjectNodeHeader *objects[LINKED_CHAIN_NODE_COUNT];
    s32 i;
    ObjectPosition *position;
    SpriteFrameState *sprite;
    LinkedObjectChainBody *object_state;
    ObjectNodeHeader *obj;

    if (has_enough_available_nodes(LINKED_CHAIN_NODE_COUNT) == 0) {
        return NULL;
    }
    for (i = 0; i < LINKED_CHAIN_NODE_COUNT; i++) {
        objects[i] = allocate_list_node(NODE_WITH_SPRITE, (i != 0) ? &objects[0]->next : &scene_object_list_anchor.next);
        if (objects[i] != NULL) {
            objects[i]->update_callback = update_linked_chain_fire_attack;
            position = objects[i]->position;
            position->x.w.i = x;
            position->y.w.i = y;
            position->z.w.i = z;
            sprite = objects[i]->sprite;
            sprite->angle_x = ANGLE_QUARTER_TURN;
            sprite->angle_z = angle + ANGLE_QUARTER_TURN;
            sprite->offset_x = 0x1000;
            sprite->scale_y = ONE;
            sprite->scale_x = ONE;
            sprite->source = &linked_object_chain_sprite_sources[i];
            sprite->tpage_abr = BLEND_ADD;
            sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
            object_state = NODE_BODY(objects[i]);
            if (i != 0) {
                object_state->head = objects[0];
            }
            object_state->ticks_left = 0x10;
            object_state->start_angle = angle;
            object_state->last_frame = LINKED_CHAIN_APPEAR_LAST_FRAME;
        } else {
            for (i--; i >= 0; i--) {
                obj = objects[i];
                object_removal_flags |= OBJECT_REMOVE_PENDING;
                obj->flags |= NODE_REMOVE;
            }
            return NULL;
        }
    }
    create_owner_positioned_sprite(objects[0], angle);
    return objects[0];
}
