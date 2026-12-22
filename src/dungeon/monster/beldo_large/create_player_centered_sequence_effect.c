#include "shared/sprite_frame_state.h"
#include "dungeon/effect/particle.h"
#include "shared/object_node.h"
#include "shared/entity.h"
#include "common.h"
#include "shared/entity_objects.h"
#include "shared/slus_callbacks.h"
#include "engine/node.h"
#include "dungeon/monster/beldo_large.h"
#include "dungeon/monster/beldo_large/encounter_position_data.h"



/* Create and initialize an object at the global position. */
void create_player_centered_sequence_effect(ActorRecord *unused_sequence, ObjectPosition *unused_transform, SpriteFrameState *unused_sprite)
{
    ObjectNodeHeader * object;
    SpriteFrameState *sub_object;
    ObjectPosition *position;
    PlayerCenteredSequenceEffectBody *effect_state;

    object = allocate_flagged_object_node(0x12);
    if (object != NULL) {
        effect_state = NODE_BODY(object);
        effect_state->frame = 0;
        (object->update_callback) = update_staged_particle_emitter;
        register_node(object, project_sprite_chain);

        sub_object = object-> sprite;
        sub_object->tpage_abr = 0x20;
        sub_object->depth_bias = 0;
        sub_object->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;

        position = object->position;
        position->x.v = view_reference_entity.x.v;
        position->y.v = view_reference_entity.y.v;
        position->z.v = view_reference_entity.z.v;

        sub_object = object-> sprite;
        sub_object->scale_y = 0x1000;
        sub_object->scale_x = 0x1000;
        sub_object->color.c.b = 0x80;
        sub_object->color.c.g = 0x80;
        sub_object->color.c.r = 0x80;
        sub_object->flags |= 0x80;

        effect_state->initial_data = encounter_object_position_template;
        sub_object->source = &effect_state->initial_data;
    }
}
