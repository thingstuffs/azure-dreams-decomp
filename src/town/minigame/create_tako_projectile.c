#include "shared/object_node.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/slus_callbacks.h"
#include "common.h"
#include "town/data.h"
#include "town/minigame.h"

extern s32 register_node(); /* Unprototyped: two, three or four arguments; retail reads only the node and draw key. */

/* Creates object 0x136 with the supplied initial state and Y position. */
void create_tako_projectile(TakoProjectileBody *init_data, s32 pos_y, s32 unused_effect_arg)
{
    ObjectNodeHeader *obj;
    ObjectPosition *data;
    SpriteFrameState *entity;

    obj = allocate_flagged_object_node(0x136);
    if (obj != 0) {
        *(TakoProjectileBody *)NODE_BODY(obj) = *init_data;
        obj->update_callback = D_8002614C;
        register_node(obj, project_sprite_chain);

        data = obj->position;
        entity = obj->sprite;
        data->x.v = 0x05380000;
        data->z.v = 0xFFE00000;
        data->y.v = pos_y;
        entity->scale_y = 0x1000;
        entity->scale_x = 0x1000;
        entity->source = tako_particle_sprite_data;
        entity->frame_index = 0;
        entity->frame_ticks = 0;
        entity->color.word = 0x00808080;
        entity->flags |= 0x80;
    }
}
