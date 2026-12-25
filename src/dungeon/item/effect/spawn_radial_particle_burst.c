#include "shared/object_node.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/dungeon_sprite_data.h"
#include "shared/slus_callbacks.h"
#include "dungeon/item/effect.h"
#include "dungeon/item.h"
#include "sdk/libgte.h"


extern s32 register_node(void *, s32 (*)(), s32, void *);


#include "dungeon/effect/sprite/rising_entries.h"
#include "dungeon/effect/sprite/moving_entries.h"
#include "dungeon/item_callbacks_api.h"

/* Spawns a central particle and sixteen particles moving radially from the given position. */
void spawn_radial_particle_burst(s16 x, s16 y, s16 z, s16 flags, s32 unused)
{
    ObjectNodeHeader *particle;
    ObjectPosition *motion;
    RadialParticleBurstBody *effect_state;
    SpriteFrameState *sprite;
    SpriteSourceEntry *frame;
    void *texture_data;
    SpriteSourceEntry *texture;
    s32 spokes_left;
    s32 angle;
    s32 color;

    particle = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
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
        effect_state->tick_count = 0;
        sprite = particle->sprite;
        if (flags & 2) {
            texture = rising_sprite_entries;
            sprite->frame_entry = texture;
            color = COLOR_NEUTRAL;
        } else if (flags & 4) {
            texture = moving_sprite_entries;
            sprite->frame_entry = texture;
            color = COLOR_NEUTRAL;
        } else {
            texture = effect_sprite_sources;
            sprite->frame_entry = texture;
            color = COLOR_NEUTRAL;
        }
        frame = sprite->frame_entry;
        texture_data = frame->source;
        sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS | SPRITE_HIDDEN;
        sprite->tpage_abr = BLEND_ADD;
        sprite->color.word = color;
        sprite->scale_x = sprite->scale_y = ONE;
        sprite->source = texture_data;
        register_node(particle, project_sprite_chain, color, sprite);
    }

    for (spokes_left = 0x10; spokes_left > 0; spokes_left--) {
        particle = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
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
            effect_state->tick_count = 0;
            sprite = particle->sprite;
            if (flags & 2) {
                texture = rising_sprite_entries;
                sprite->frame_entry = texture;
                color = COLOR_NEUTRAL;
            } else if (flags & 4) {
                texture = moving_sprite_entries;
                sprite->frame_entry = texture;
                color = COLOR_NEUTRAL;
            } else {
                texture = effect_sprite_sources;
                sprite->frame_entry = texture;
                color = COLOR_NEUTRAL;
            }
            frame = sprite->frame_entry;
            texture_data = frame->source;
            sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS | SPRITE_HIDDEN;
            sprite->tpage_abr = BLEND_ADD;
            sprite->color.word = color;
            sprite->scale_x = sprite->scale_y = ONE;
            sprite->source = texture_data;
            register_node(particle, project_sprite_chain, color, sprite);
        }
    }
}
