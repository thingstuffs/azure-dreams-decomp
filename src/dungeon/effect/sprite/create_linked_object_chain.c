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





/* Creates 18 linked sprites at the given position, a quarter turn past the angle; removes them all if one cannot be
 * made. */
void *create_linked_object_chain(s16 x, s16 y, s16 z, s16 angle)
{
    ObjectNodeHeader *objects[18];
    s32 i;
    ObjectPosition *position;
    SpriteFrameState *node;
    LinkedObjectChainBody *object_state;
    ObjectNodeHeader *obj;

    if (has_enough_available_nodes(18) == 0) {
        return NULL;
    }
    for (i = 0; i < 18; i++) {
        objects[i] = allocate_list_node(NODE_WITH_SPRITE, (i != 0) ? &objects[0]->next : &scene_object_list_anchor.next);
        if (objects[i] != NULL) {
            objects[i]->update_callback = update_linked_chain_fire_attack;
            position = objects[i]->position;
            position->x.w.i = x;
            position->y.w.i = y;
            position->z.w.i = z;
            node = objects[i]->sprite;
            node->angle_x = ANGLE_QUARTER_TURN;
            node->angle_z = angle + ANGLE_QUARTER_TURN;
            node->offset_x = 0x1000;
            node->scale_y = ONE;
            node->scale_x = ONE;
            node->source = &linked_object_chain_sprite_sources[i];
            node->tpage_abr = BLEND_ADD;
            node->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
            object_state = NODE_BODY(objects[i]);
            if (i != 0) {
                object_state->head = objects[0];
            }
            object_state->ticks_left = 0x10;
            object_state->start_angle = angle;
            object_state->last_frame = 7;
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
