#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "shared/object_flags.h"
#include "shared/dungeon_status.h"
#include "shared/dungeon_moving_views.h"
#include "engine/node/allocation.h"
#include "dungeon/effect/sprite.h"
#include "engine/node.h"
#include "dungeon/system.h"
#include "dungeon/effect/sprite_callbacks_api.h"

#include "dungeon/effect/sprite/directional_entries.h"
#include "shared/audio_commands.h"

enum {
    ORBIT_CONTROLLER_BURST = 0x0,
    ORBIT_CONTROLLER_WAIT = 0x1,
    ORBIT_CONTROLLER_WAIT_REMOVE = 0xFF
};

/* Try to start 151 particles at the center, alternating direction on each attempt. Count the burst as the first
 * of 60 ticks, then wait eight more before ending the action and removing the controller. */
void update_orbiting_particle_swarm(RotatingEffectBody *controller) {
    OrbitingEffectParticleBody *particle;
    s32 spawn_index;
    void *sprite_source;
    SpriteFrameState *sprite;
    ObjectNodeHeader *entry;

    switch (controller->phase) {
    case ORBIT_CONTROLLER_BURST:
        controller->ticks = 60;
        controller->phase++;
        play_sound_if_enabled(AUDIO_RADIAL_SWARM);
        for (spawn_index = 0x96; spawn_index >= 0; spawn_index--) {
            entry = alloc_list_node(NODE_WITH_ANIMATION | NODE_EVICTABLE, &scene_object_list_anchor.next);
            if (entry != NULL) {
                particle = NODE_BODY(entry);
                entry->update_callback = update_orbiting_effect_particle;
                register_node(entry, project_sprite_chain);
                sprite = entry->sprite;
                entry->position->x.w.i = controller->center.x;
                entry->position->y.w.i = controller->center.y;
                entry->position->z.w.i = controller->center.z;
                sprite->scale_x = sprite->scale_y = ONE / 4;
                sprite->tpage_abr = BLEND_ADD;
                sprite->frame_entry = directional_sprite_entries;
                sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                sprite_source = directional_sprite_entries[0].source;
                sprite->frame_index = 0;
                sprite->frame_ticks = 0;
                sprite->color.word = 0;
                sprite->source = sprite_source;
                __builtin_memcpy(&particle->origin, &controller->center, sizeof(controller->center));
                particle->turn_direction = (spawn_index & 1) ? ORBIT_INCREASE_ANGLE : ORBIT_DECREASE_ANGLE;
                entry->position->z.w.i = controller->center.z;
            }
        }
    /* fallthrough */
    case ORBIT_CONTROLLER_WAIT:
        controller->ticks--;
        if (controller->ticks <= 0) {
            controller->ticks = 8;
            controller->phase = ORBIT_CONTROLLER_WAIT_REMOVE;
        }
        return;
    case ORBIT_CONTROLLER_WAIT_REMOVE:
        controller->ticks--;
        if (controller->ticks <= 0) {
            g_dungeon_status.activity_counts.parts.pending_action_count--;
            NODE_MARK_REMOVE(controller);
        }

        return;
    }
}
