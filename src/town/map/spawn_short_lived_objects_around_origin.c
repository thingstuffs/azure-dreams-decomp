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
            void *allocation = allocate_list_node(NODE_WITH_ANIMATION | NODE_EVICTABLE, &scene_object_list_anchor.next);

            if (allocation != NULL) {
                SpriteFrameState *primitive;
                ShortLivedParticleBody *particle;

                object = allocation;
                object->update_callback = callback;
                register_node(object, project_sprite_chain);
                primitive = object->sprite;
                *object->position = *origin;

                object->position->x.v +=
                    ((rand() % 255) - 0x80) * 0x40000;
                object->position->y.v +=
                    ((rand() % 255) - 0x80) * 0x40000;

                primitive->scale_x = primitive->scale_y = ONE;
                allocation = NODE_BODY(object);
                if (origin->velocity_x.v < 0) {
                    primitive->flags |= SPRITE_FLIP_X;
                }
                resource = short_lived_particle_sprite_sources;
                primitive->frame_entry = resource;
                primitive->source = resource->source;
                primitive->frame_index = 0;
                primitive->frame_ticks = 0;
                primitive->color.word = COLOR_NEUTRAL;
                particle = allocation;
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
