#include "shared/object_node.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/dungeon_sprite_data.h"
#include "m2c_compat.h"
#include "shared/slus_callbacks.h"
#include "dungeon/item/effect.h"
#include "dungeon/item.h"
#include "sdk/libgte.h"

#ifndef NULL
#define NULL 0
#endif

extern void register_node(void *, u8 *, s32, void *);


#include "dungeon/effect/sprite/rising_entries.h"
#include "dungeon/effect/sprite/moving_entries.h"
#include "dungeon/item_callbacks_api.h"


typedef struct S_80099C58_3 {
    u8 pad_00[0x4];
    void * unk_04;
} S_80099C58_3;   /* v1 in spawn_radial_particle_burst */

/* Spawns a central particle and sixteen particles moving radially from the given position. */
void spawn_radial_particle_burst(s16 x, s16 y, s16 z, s16 flags, s32 unused)
{
    ObjectNodeHeader *particle;
    ObjectPosition *motion;
    RadialParticleBurstBody *effect_state;
    SpriteFrameState *sprite;
    S_80099C58_3 *texture_data;
    void *texture;
    s32 spokes_left;
    s32 angle;
    s32 color;

    particle = allocate_flagged_object_node(0x212);
    if (particle != NULL) {
        effect_state = NODE_BODY(particle);
        motion = particle->position;
        particle->update_callback = advance_or_block_fading_record;
        motion->x.w.i = x;
        effect_state->x = x;
        motion->y.w.i = y;
        effect_state->y = y;
        motion->z.w.i = z;
        effect_state->z = z;
        effect_state->tick_count.s = 0;
        sprite = particle->sprite;
        if (flags & 2) {
            texture = rising_sprite_entries;
            sprite->frame_entry = texture;
            color = 0x808080;
        } else if (flags & 4) {
            texture = &moving_sprite_entries;
            sprite->frame_entry = texture;
            color = 0x808080;
        } else {
            texture = effect_sprite_sources;
            sprite->frame_entry = texture;
            color = 0x808080;
        }
        texture_data = sprite->frame_entry;
        texture_data = texture_data->unk_04;
        sprite->flags |= 0x8C;
        sprite->tpage_abr = 0x20;
        sprite->color.word = color;
        sprite->scale_y = ONE;
        sprite->scale_x = ONE;
        sprite->source = texture_data;
        register_node(particle, project_sprite_chain, color, sprite);
    }

    for (spokes_left = 0x10; spokes_left > 0; spokes_left--) {
        particle = allocate_flagged_object_node(0x212);
        if (particle != NULL) {
            effect_state = NODE_BODY(particle);
            angle = spokes_left << 8;
            motion = particle->position;
            particle->update_callback = advance_or_block_fading_record;
            effect_state->radial_mode = 1;
            motion->x.w.i = x;
            effect_state->x = x;
            motion->y.w.i = y;
            effect_state->y = y;
            motion->z.w.i = z;
            effect_state->z = z;
            motion->velocity_z.v = rcos(angle) << 7;
            motion->velocity_x.v = rsin(angle) << 7;
            effect_state->tick_count.s = 0;
            sprite = particle->sprite;
            if (flags & 2) {
                texture = rising_sprite_entries;
                sprite->frame_entry = texture;
                color = 0x808080;
            } else if (flags & 4) {
                texture = &moving_sprite_entries;
                sprite->frame_entry = texture;
                color = 0x808080;
            } else {
                texture = effect_sprite_sources;
                sprite->frame_entry = texture;
                color = 0x808080;
            }
            texture_data = sprite->frame_entry;
            texture_data = texture_data->unk_04;
            sprite->flags |= 0x8C;
            sprite->tpage_abr = 0x20;
            sprite->color.word = color;
            sprite->scale_y = ONE;
            sprite->scale_x = ONE;
            sprite->source = texture_data;
            register_node(particle, project_sprite_chain, color, sprite);
        }
    }
}
