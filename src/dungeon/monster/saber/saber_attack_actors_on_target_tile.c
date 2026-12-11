#include "common.h"
#include "records/Rec_func_80174800_arg0.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/monster/saber.h"




extern ActorRecord *prepare_directional_attack(ActorRecord *, SpriteFrameState *, u32, s32, ActorRecord *);

/*
 * Scans the actor ring at the target tile and height, preparing an attack for each entry outside
 * classes 0x33-0x36.
 */
void saber_attack_actors_on_target_tile(ActorRecord *node, s32 tile_x, s32 tile_y, s16 target_height)
{
    s32 match_x = tile_x;
    s32 match_y = tile_y;
    ActorRecord *head = node;
    ActorRecord *actor = head;
    SpriteFrameState *sprite;

    sprite = NODE_HEADER(head)->sprite;
    node = NODE_BODY(actor->next_actor_header);
    while (node != head) {
        SpriteFrameState *tile = NODE_HEADER(node)->sprite;
        ObjectPosition *height_data = NODE_HEADER(node)->position;
        s16 height;

        if ((tile->tile_x == (match_x & 0xFFFF)) &&
            (tile->tile_y == (match_y & 0xFFFF)) &&
            (height = height_data->z.w.i, height <= target_height + 0x38) &&
            (height > target_height - 0x38) &&
            ((u32)(node->species - 0x33) >= 4U)) {
            actor->accuracy = 0x7C;
            actor->attack_bonus =
                ((s32)(actor->current_attack * 3) >> 1);
            prepare_directional_attack(actor, sprite,
                          actor->facing, 1, 0);
        }
        node = NODE_BODY(node->next_actor_header);
    }
}
