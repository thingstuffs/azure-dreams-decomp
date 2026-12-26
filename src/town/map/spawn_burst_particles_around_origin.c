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


/* Spawns particles around the origin, emits a burst, then marks the effect finished. */
void spawn_burst_particles_around_origin(BurstParticleSpawnerObject *self, ObjectPosition *origin)
{
    s32 state;
    s16 timer;
    s32 spawn_count;
    s32 rand_value;
    ObjectNodeHeader *object;
    SpriteFrameState *sprite;
    TownBurstParticleBody *motion;
    ObjectPosition *position;
    ObjectPosition *velocity;
    void (*object_type_2)();
    SpriteSourceEntry *sprite_type_2;

    timer = self->timer - 1;
    state = self->state;
    self->timer = timer;
    switch (state) {
    case 0:
        spawn_count = 7;
        object_type_2 = update_effect_motion_size_and_brightness;
        sprite_type_2 = town_burst_particle_sprite_sources;
        while (spawn_count >= 0) {
            object = allocate_list_node(NODE_WITH_ANIMATION | NODE_EVICTABLE, &scene_object_list_anchor.next);
            if (object != 0) {
                object->update_callback = object_type_2;
                register_node(object, project_sprite_chain);
                sprite = object->sprite;
                motion = NODE_BODY(object);

                rand_value = rand();
                position = object->position;
                position->x.v = origin->x.v + (((rand_value & 0x1FF) - 0x100) << 13);
                rand_value = rand();
                position = object->position;
                position->y.v = origin->y.v + (((rand_value & 0x1FF) - 0x100) << 13);
                rand_value = rand();
                position = object->position;
                position->z.v = origin->z.v + (((rand_value & 0x1FF) - 0x100) << 13);

                motion->target_x = origin->x.w.i;
                motion->target_y = origin->y.w.i;
                motion->target_z = origin->z.w.i;
                sprite->scale_x = sprite->scale_y = 0x100;
                sprite->tpage_abr = BLEND_ADD;
                sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                motion->ticks_left = 6;
                sprite->frame_entry = sprite_type_2;
                sprite->source = sprite_type_2->source;
                sprite->frame_index = 0;
                sprite->frame_ticks = 0;
                sprite->color.word = 0x101010;
            }
            spawn_count--;
        }
        if (test_resident_bit(F_selfy_magic_trg) != 0) {
            self->state++;
            return;
        }
        return;

    case 1:
    {
        void (*object_type)();
        SpriteSourceEntry *sprite_type;
        spawn_count = 0x64;
        object_type = update_effect_motion_size_and_brightness;
        sprite_type = town_burst_particle_sprite_sources;
        while (spawn_count >= 0) {
            object = allocate_list_node(NODE_WITH_ANIMATION | NODE_EVICTABLE, &scene_object_list_anchor.next);
            motion = NODE_BODY(object);
            if (object != 0) {
                object->update_callback = object_type;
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
                motion->ticks_left = 0xF;
                motion->phase = 1;
                sprite->frame_entry = sprite_type;
                sprite->source = sprite_type->source;
                sprite->frame_index = 0;
                sprite->frame_ticks = 0;
                sprite->color.word = COLOR_NEUTRAL;
            }
            spawn_count--;
        }
        self->timer = 0x10; self->state++;
        return;

    }
    case 2:
        if (timer < 0) {
            NODE_MARK_REMOVE(self);
        }

        return;
    default:
        return;
    }
}
