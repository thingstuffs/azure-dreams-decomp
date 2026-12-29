#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "shared/object_flags.h"
#include "town/map/animation.h"
#include "town/map/short_lived_particle.h"

#include "engine/node.h"
#include "sdk/libc.h"
#include "town/map/motion.h"

/* Spawn short-lived objects around the origin and set expiry flags when the timer ends. */
void spawn_short_lived_objects_around_origin(ShortLivedSpawnerObject *self, ObjectPosition *origin) {
    s32 remaining = self->attempts_minus_one;

    if (remaining >= 0) {
        void *callback = update_effect_motion_and_fade;
        SpriteSourceEntry *resource;

        do {
            ObjectNodeHeader *object;
            void *node_or_body = allocate_list_node(NODE_WITH_ANIMATION | NODE_EVICTABLE, &scene_object_list_anchor.next);

            if (node_or_body != NULL) {
                SpriteFrameState *sprite;
                ShortLivedParticleBody *particle;

                object = node_or_body;
                object->update_callback = callback;
                register_node(object, project_sprite_chain);
                sprite = object->sprite;
                *object->position = *origin;

                object->position->x.v +=
                    ((rand() % 255) - 0x80) * 0x40000;
                object->position->y.v +=
                    ((rand() % 255) - 0x80) * 0x40000;

                sprite->scale_x = sprite->scale_y = ONE;
                node_or_body = NODE_BODY(object);
                if (origin->velocity_x.v < 0) {
                    sprite->flags |= SPRITE_FLIP_X;
                }
                resource = short_lived_particle_sprite_sources;
                sprite->frame_entry = resource;
                sprite->source = resource->source;
                sprite->frame_index = 0;
                sprite->frame_ticks = 0;
                sprite->color.word = COLOR_NEUTRAL;
                particle = node_or_body;
                particle->remaining_ticks = 10;
            }
            remaining--;
        } while (remaining >= 0);
    }

    self->timer--;
    if (self->timer <= 0) {
        NODE_MARK_REMOVE(self);
    }
}
