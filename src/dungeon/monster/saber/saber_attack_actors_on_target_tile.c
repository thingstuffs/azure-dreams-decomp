#include "common.h"
#include "records/Rec_func_80174800_arg0.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/monster/saber.h"

typedef struct S_80174800_0_pre {
    void * unk_00;
    u8 pad_04[0x10];
} S_80174800_0_pre;   /* the 0x14 bytes before head in saber_attack_actors_on_target_tile, addressed as head[-1] */

typedef struct S_80174800_1_pre {
    void * unk_00;
    void * unk_04;
    u8 pad_08[0x10];
} S_80174800_1_pre;   /* the 0x18 bytes before arg0 in saber_attack_actors_on_target_tile, addressed as arg0[-1] */




extern struct Ent *prepare_directional_attack();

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
    void *owner;

    owner = NODE_HEADER(head)->sprite;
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
            prepare_directional_attack(actor, owner,
                          actor->facing, 1, 0);
        }
        node = NODE_BODY(node->next_actor_header);
    }
}
