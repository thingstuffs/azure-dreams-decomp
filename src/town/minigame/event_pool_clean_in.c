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
s32 event_pool_clean_in(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3)
{
    ObjectPosition *origin;
    s32 color;
    s32 *motion;
    s32 origin_z;
    ObjectNodeHeader *object;
    SpriteFrameState *object_part;
    EffectPhaseTimer16 *body;

    object = allocate_flagged_object_node(NODE_WITH_ANIMATION | NODE_TOWN_OBJECT);
    if (object != NULL) {
        SD_Call(AUDIO_THROW);
        motion = object->position;
        object->update_callback = &update_motion_spawn_particles;
        body = NODE_BODY(object);
        register_node(object, project_sprite_chain);
        body->timer = 0x10;
        color = COLOR_NEUTRAL;
        motion[0] = view_reference_entity.x.v;
        origin = &view_reference_entity;
        motion[1] = origin->y.v;
        origin_z = origin->z.v;
        motion[3] = 0x100000;
        motion[5] = -0x100000;
        motion[2] = origin_z + (-0x600000);
        object_part = object->sprite;
        object_part->scale_x = object_part->scale_y = ONE;
        object_part->source = pool_clean_effect_sprite_source;
        object_part->color.word = color;
    }
    return 0;
}
