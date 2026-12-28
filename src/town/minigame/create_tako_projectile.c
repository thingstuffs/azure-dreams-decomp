#include "shared/object_node.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/slus_callbacks.h"
#include "common.h"
#include "town/data.h"
#include "town/minigame.h"
#include "engine/node/registration.h"

/* Creates a tako projectile with a copy of the given data at the given y, at a fixed x and height, its sprite
 * hidden. */
void create_tako_projectile(TakoProjectileBody *init_data, s32 pos_y, s32 unused_effect_arg)
{
    ObjectNodeHeader *obj;
    TakoProjectileBody *projectile;
    ObjectPosition *data;
    SpriteFrameState *entity;

    obj = allocate_flagged_object_node(NODE_WITH_ANIMATION | NODE_TOWN_OBJECT);
    if (obj != 0) {
        projectile = NODE_BODY(obj);
        *projectile = *init_data;
        obj->update_callback = update_tako_shot;
        register_node(obj, project_sprite_chain);

        data = obj->position;
        entity = obj->sprite;
        data->x.v = WORLD_UNITS(0x538);
        data->z.v = WORLD_UNITS(-32);
        data->y.v = pos_y;
        entity->scale_x = entity->scale_y = ONE;
        entity->source = tako_particle_sprite_data;
        entity->frame_index = 0;
        entity->frame_ticks = 0;
        entity->color.word = COLOR_NEUTRAL;
        entity->flags |= SPRITE_HIDDEN;
    }
}
