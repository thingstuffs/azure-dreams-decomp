#include "engine/node/allocation.h"
#include "shared/entity_height_offsets.h"
#include "engine/node/registration.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "dungeon/actor/object.h"
#include "dungeon/actor/effect.h"

/* Creates a sprite object at the given position with a source-dependent Z offset. */
struct ObjectNodeHeader *create_offset_sprite_object_with_z(s16 pos_x, s16 pos_y, s16 pos_z, ActorRecord *actor) {
    ObjectNodeHeader *object;
    ObjectPosition *position;
    SpriteFrameState *sprite;
    OffsetSpritePulseBody *pulse;

    object = alloc_list_node(NODE_WITH_SPRITE, &scene_object_list_anchor.next);
    if (object != NULL) {
        object->update_callback = &update_effect_fade_scale_and_pulse;
        register_node(object, project_sprite_chain);
        position = object->position;
        position->x.w.i = pos_x;
        position->y.w.i = pos_y;
        position->z.w.i =
            pos_z - (entity_height_offsets[actor->creature.species] >> 1);
        sprite = object->sprite;
        sprite->source = &offset_sprite_object_source;
        sprite->scale_x = sprite->scale_y = ONE;
        pulse = NODE_BODY(object);
        pulse->source_body = actor;
        pulse->ticks_left = 16;
    }
    return object;
}
