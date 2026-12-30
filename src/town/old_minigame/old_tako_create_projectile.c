#include "shared/entity.h"
#include "town/scene/animation.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "shared/vector.h"
#include "town/scene/object.h"
#include "town/scene/score_sprite_data.h"
#include "town/devkit/old_minigame_imports.h"



/* Copy the shot settings and spawn a hidden projectile at the supplied Y, X 0x538 and Z -32. */
void old_tako_create_projectile(const TakoProjectileBody *init_data, s32 y_position, s32 unused)
{
    ObjectPosition *position;
    ObjectNodeHeader *object;
    TakoProjectileBody *body;
    SpriteFrameState *sprite;

    object = old_minigame_allocate_flagged_object_node(NODE_WITH_ANIMATION | NODE_TOWN_OBJECT);
    if (object != NULL) {
        body = NODE_BODY(object);
        *body = *init_data;
        object->update_callback = old_tako_update_projectile;
        old_minigame_register_node(object, old_minigame_project_sprite_chain);
        position = object->position;
        sprite = object->sprite;
        position->x.v = WORLD_UNITS(0x538);
        position->y.v = y_position;
        position->z.v = WORLD_UNITS(-32);
        sprite->scale_x = sprite->scale_y = ONE;
        sprite->source = old_tako_projectile_sprite_source;
        sprite->frame_index = 0;
        sprite->frame_ticks = 0;
        sprite->color.word = COLOR_NEUTRAL;
        sprite->flags |= SPRITE_HIDDEN;
    }
}
