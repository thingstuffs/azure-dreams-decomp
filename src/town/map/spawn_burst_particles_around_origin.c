#include "script_symbols.h"
#include "common.h"
#include "town/map/burst_particle_body.h"
#include "shared/sprite_source.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "shared/object_flags.h"
#include "engine/node.h"
#include "engine/runtime.h"
#include "sdk/libc.h"
#include "town/map.h"
#include "town/map/motion.h"
#include "script_symbols.h"


/* Values of BurstParticleSpawnerObject.state. */
enum TownBurstState {
    /* Spawn up to eight particles per tick that converge on the origin until Selfi's magic trigger is set */
    TOWN_BURST_GATHER = 0,
    TOWN_BURST_SCATTER = 1, /* Launch up to 101 particles with random velocities and start the removal timer */
    TOWN_BURST_WAIT_REMOVAL = 2, /* Count down from 16 and remove the spawner when the timer goes negative */
};

/* Spawns particles that draw in to the origin until F_selfy_magic_trg is set, then spawns a burst outward and
 * retires. */
void spawn_burst_particles_around_origin(BurstParticleSpawnerObject *self, ObjectPosition *origin)
{
    s32 state;
    s16 timer;
    s32 spawn_index;
    s32 rand_value;
    ObjectNodeHeader *object;
    SpriteFrameState *sprite;
    TownBurstParticleBody *particle;
    ObjectPosition *position;
    ObjectPosition *velocity;
    void (*update_callback)();
    SpriteSourceEntry *gather_frame;

    timer = self->timer - 1;
    state = self->state;
    self->timer = timer;
    switch (state) {
    case TOWN_BURST_GATHER:
        spawn_index = 7;
        update_callback = update_effect_motion_size_and_brightness;
        gather_frame = town_burst_particle_sprite_sources;
        while (spawn_index >= 0) {
            object = allocate_list_node(NODE_WITH_ANIMATION | NODE_EVICTABLE, &scene_object_list_anchor.next);
            if (object != 0) {
                object->update_callback = update_callback;
                register_node(object, project_sprite_chain);
                sprite = object->sprite;
                particle = NODE_BODY(object);

                rand_value = rand();
                position = object->position;
                position->x.v = origin->x.v + (((rand_value & 0x1FF) - 0x100) << 13);
                rand_value = rand();
                position = object->position;
                position->y.v = origin->y.v + (((rand_value & 0x1FF) - 0x100) << 13);
                rand_value = rand();
                position = object->position;
                position->z.v = origin->z.v + (((rand_value & 0x1FF) - 0x100) << 13);

                particle->target_x = origin->x.w.i;
                particle->target_y = origin->y.w.i;
                particle->target_z = origin->z.w.i;
                sprite->scale_x = sprite->scale_y = 0x100;
                sprite->tpage_abr = BLEND_ADD;
                sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                particle->ticks_left = 6;
                sprite->frame_entry = gather_frame;
                sprite->source = gather_frame->source;
                sprite->frame_index = 0;
                sprite->frame_ticks = 0;
                sprite->color.word = 0x101010;
            }
            spawn_index--;
        }
        if (test_resident_bit(F_selfy_magic_trg) != 0) {
            self->state++;
            return;
        }
        return;

    case TOWN_BURST_SCATTER:
    {
        void (*burst_callback)();
        SpriteSourceEntry *scatter_frame;
        spawn_index = 0x64;
        burst_callback = update_effect_motion_size_and_brightness;
        scatter_frame = town_burst_particle_sprite_sources;
        while (spawn_index >= 0) {
            object = allocate_list_node(NODE_WITH_ANIMATION | NODE_EVICTABLE, &scene_object_list_anchor.next);
            particle = NODE_BODY(object);
            if (object != 0) {
                object->update_callback = burst_callback;
                register_node(object, project_sprite_chain);
                sprite = object->sprite;

                rand_value = rand();
                position = object->position;
                position->x.v = origin->x.v + (((rand_value & 0x1FF) - 0x100) << 10);
                rand_value = rand();
                position = object->position;
                position->y.v = origin->y.v + (((rand_value & 0x1FF) - 0x100) << 10);
                rand_value = rand();
                position = object->position;
                position->z.v = origin->z.v + (((rand_value & 0x1FF) - 0x100) << 10);
                rand_value = rand();
                velocity = object->position;
                velocity->velocity_x.v = ((rand_value & 0x1FF) - 0x100) << 14;
                rand_value = rand();
                velocity = object->position;
                velocity->velocity_y.v = ((rand_value & 0x1FF) - 0x100) << 14;
                rand_value = rand();
                velocity = object->position;
                velocity->velocity_z.v = ((rand_value & 0x1FF) - 0x100) << 12;

                sprite->scale_x = sprite->scale_y = ONE / 8;
                sprite->tpage_abr = BLEND_ADD;
                sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                particle->ticks_left = 0xF;
                particle->phase = BURST_PARTICLE_SCATTER;
                sprite->frame_entry = scatter_frame;
                sprite->source = scatter_frame->source;
                sprite->frame_index = 0;
                sprite->frame_ticks = 0;
                sprite->color.word = COLOR_NEUTRAL;
            }
            spawn_index--;
        }
        self->timer = 0x10; self->state++;
        return;

    }
    case TOWN_BURST_WAIT_REMOVAL:
        if (timer < 0) {
            NODE_MARK_REMOVE(self);
        }

        return;
    default:
        return;
    }
}
