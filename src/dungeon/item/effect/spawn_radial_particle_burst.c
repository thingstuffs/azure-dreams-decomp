#include "shared/object_node.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/dungeon_sprite_data.h"
#include "shared/slus_callbacks.h"
#include "dungeon/item/effect.h"
#include "dungeon/item.h"
#include "engine/node/registration.h"
#include "sdk/libgte.h"

#include "dungeon/effect/sprite/rising_entries.h"
#include "dungeon/effect/sprite/moving_entries.h"
#include "dungeon/item_callbacks_api.h"
#include "shared/actor_property_flags.h"

/* Spawns a central particle and sixteen particles moving radially from the given position. */
void spawn_radial_particle_burst(s16 x, s16 y, s16 z, s16 property_flags, s32 unused) {
    ObjectNodeHeader *particle;
    ObjectPosition *motion;
    RadialParticleBurstBody *effect_state;
    SpriteFrameState *sprite;
    SpriteSourceEntry *animation;
    s32 spokes_left;
    s32 angle;

    particle = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (particle != NULL) {
        SpriteSourceEntry *frame;
        void *sprite_commands;

        effect_state = NODE_BODY(particle);
        motion = particle->position;
        particle->update_callback = update_radial_burst_particle;
        motion->x.w.i = x;
        effect_state->x = x;
        motion->y.w.i = y;
        effect_state->y = y;
        motion->z.w.i = z;
        effect_state->z = z;
        effect_state->tick_count = 0;
        sprite = particle->sprite;
        if (property_flags & ACTOR_ELEMENT_WATER) {
            animation = rising_sprite_entries;
            sprite->frame_entry = animation;
        } else if (property_flags & ACTOR_ELEMENT_WIND) {
            animation = moving_sprite_entries;
            sprite->frame_entry = animation;
        } else {
            animation = effect_sprite_sources;
            sprite->frame_entry = animation;
        }
        frame = sprite->frame_entry;
        sprite_commands = frame->source;
        sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS | SPRITE_HIDDEN;
        sprite->tpage_abr = BLEND_ADD;
        sprite->color.word = COLOR_NEUTRAL;
        sprite->scale_x = sprite->scale_y = ONE;
        sprite->source = sprite_commands;
        register_node(particle, project_sprite_chain);
    }

    for (spokes_left = 0x10; spokes_left > 0; spokes_left--) {
        particle = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
        if (particle != NULL) {
            SpriteSourceEntry *frame;
            void *sprite_commands;

            effect_state = NODE_BODY(particle);
            angle = spokes_left << 8;
            motion = particle->position;
            particle->update_callback = update_radial_burst_particle;
            effect_state->radial_mode = BURST_PARTICLE_SPOKE;
            motion->x.w.i = x;
            effect_state->x = x;
            motion->y.w.i = y;
            effect_state->y = y;
            motion->z.w.i = z;
            effect_state->z = z;
            motion->velocity_z.v = rcos(angle) << 7;
            motion->velocity_x.v = rsin(angle) << 7;
            effect_state->tick_count = 0;
            sprite = particle->sprite;
            if (property_flags & ACTOR_ELEMENT_WATER) {
                animation = rising_sprite_entries;
                sprite->frame_entry = animation;
            } else if (property_flags & ACTOR_ELEMENT_WIND) {
                animation = moving_sprite_entries;
                sprite->frame_entry = animation;
            } else {
                animation = effect_sprite_sources;
                sprite->frame_entry = animation;
            }
            frame = sprite->frame_entry;
            sprite_commands = frame->source;
            sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS | SPRITE_HIDDEN;
            sprite->tpage_abr = BLEND_ADD;
            sprite->color.word = COLOR_NEUTRAL;
            sprite->scale_x = sprite->scale_y = ONE;
            sprite->source = sprite_commands;
            register_node(particle, project_sprite_chain);
        }
    }
}
