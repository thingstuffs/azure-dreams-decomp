#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "town/minigame/pool_palette_data.h"
#include "shared/entity_objects.h"
#include "shared/slus_callbacks.h"
#include "shared/entity.h"
#include "shared/dungeon_effect_views.h"
#include "engine/node.h"
#include "slus.h"
#include "town/minigame.h"
#include "town/minigame/dispatch.h"



/* event_pool_clean_in: creates the pool cleaning object and initializes its motion and display. */
s32 event_pool_clean_in(void)
{
    ObjectPosition *origin;
    s32 color;
    ObjectPosition *motion;
    s32 origin_z;
    ObjectNodeHeader *object;
    SpriteFrameState *sprite;
    EffectPhaseTimer16 *body;

    object = allocate_flagged_object_node(NODE_WITH_ANIMATION | NODE_TOWN_OBJECT);
    if (object != NULL) {
        SD_Call(AUDIO_THROW);
        motion = object->position;
        object->update_callback = &update_pool_cleaning_effect;
        body = NODE_BODY(object);
        register_node(object, project_sprite_chain);
        body->timer = 0x10;
        color = COLOR_NEUTRAL;
        motion->x.v = view_reference_entity.x.v;
        origin = &view_reference_entity;
        motion->y.v = origin->y.v;
        origin_z = origin->z.v;
        motion->velocity_x.v = 0x100000;
        motion->velocity_z.v = -0x100000;
        motion->z.v = origin_z + (-0x600000);
        sprite = object->sprite;
        sprite->scale_x = sprite->scale_y = ONE;
        sprite->source = pool_clean_effect_sprite_source;
        sprite->color.word = color;
    }
    return 0;
}
