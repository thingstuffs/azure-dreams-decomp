#include "dungeon/item/slot_view_marker.h"
#include "common.h"
#include "shared/object_node.h"
#include "engine/node.h"
#include "dungeon/system.h"
#include "dungeon/monster/kewne.h"
#include "dungeon/item.h"
#include "shared/audio_commands.h"

/* This placement of advance_linked_particle_effect_state updates the new controller. */

/* The controller follows the source position and starts with its facing. */
void create_linked_source_object(ActorRecord *source_actor) {
    ObjectNodeHeader *controller;
    LinkedParticleEffectBody *body;

    controller = allocate_list_node(NODE_SPRITE | NODE_EVICTABLE, &NODE_HEADER(source_actor)->next);
    if (controller != 0) {
        controller->update_callback = advance_linked_particle_effect_state;
        body = NODE_BODY(controller);
        body->owner = source_actor;
        controller->position = NODE_HEADER(source_actor)->position;
        body->owner_facing = source_actor->creature.facing;
        play_sound_if_enabled(AUDIO_SPELL_CAST);
    }
}
