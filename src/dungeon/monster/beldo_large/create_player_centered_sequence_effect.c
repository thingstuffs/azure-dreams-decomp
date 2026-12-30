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

/* Create the hidden emitter of a staged particle effect at the player's position. */
void create_player_centered_sequence_effect(ActorRecord *unused_actor, ObjectPosition *unused_position,
                                            SpriteFrameState *unused_sprite) {
    ObjectNodeHeader *object;
    SpriteFrameState *sprite;
    ObjectPosition *position;
    PlayerCenteredSequenceEffectBody *effect_state;

    object = alloc_flagged_object_node(NODE_WITH_SPRITE);
    if (object != NULL) {
        effect_state = NODE_BODY(object);
        effect_state->frame = 0;
        object->update_callback = update_staged_particle_emitter;
        register_node(object, project_sprite_chain);

        sprite = object->sprite;
        sprite->tpage_abr = BLEND_ADD;
        sprite->depth_bias = 0;
        sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;

        position = object->position;
        position->x.v = view_reference_entity.x.v;
        position->y.v = view_reference_entity.y.v;
        position->z.v = view_reference_entity.z.v;

        sprite = object->sprite;
        sprite->scale_x = sprite->scale_y = ONE;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
        sprite->flags |= SPRITE_HIDDEN;

        effect_state->sprite_source = encounter_sprite_texture_template;
        sprite->source = &effect_state->sprite_source;
    }
}
