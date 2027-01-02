#include "dungeon/item/slot_view_marker.h"
#include "common.h"
#include "shared/object_node.h"
#include "engine/node.h"
#include "dungeon/system.h"
#include "dungeon/monster/kewne.h"
#include "dungeon/item.h"
#include "shared/audio_commands.h"

/* This placement of update_linked_particle_effect_state updates the new controller. */

/* The controller follows the source position and starts with its facing. */
void create_kewne_spell_particle_controller(ActorRecord *source_actor) {
    ObjectNodeHeader *controller;
    LinkedParticleEffectBody *body;

    controller = alloc_list_node(NODE_SPRITE | NODE_EVICTABLE, &NODE_HEADER(source_actor)->next);
    if (controller != NULL) {
        controller->update_callback = update_linked_particle_effect_state;
        body = NODE_BODY(controller);
        body->owner = source_actor;
        controller->position = NODE_HEADER(source_actor)->position;
        body->owner_facing = source_actor->creature.facing;
        play_sound_if_enabled(AUDIO_SPELL_CAST);
    }
}
