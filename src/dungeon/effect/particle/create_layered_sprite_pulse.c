#include "shared/object_node.h"
#include "dungeon/effect/sprite/create_coordinate_sprite_effect.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/slus_callbacks.h"
#include "shared/entity.h"

#include "dungeon/effect/particle.h"
#include "engine/node.h"
#include "slus.h"


/* Creates sixteen sprites, 64 units above the given position, each wider and taller than the one before. */
void create_layered_sprite_pulse(ObjectPosition *origin) {
    s32 effect_index;
    s16 initial_ticks;
    void (*update)(LayeredSpritePulseBody *, ObjectPosition *, SpriteFrameState *);
    SpriteFrameState *render_params;
    ObjectPosition *position;
    SpriteFrameState *sprite;
    ObjectNodeHeader *effect;
    LayeredSpritePulseBody *effect_state;

    effect_index = 0;
    initial_ticks = 0xE;
    update = update_flickering_layer_sprite;
    do {
        effect = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
        if (effect != NULL) {
            effect_state = NODE_BODY(effect);
            effect_state->ticks_remaining = initial_ticks;
            effect_state->total_ticks = initial_ticks;
            effect->update_callback = update;
            register_node(effect, project_sprite_chain);
            render_params = effect->sprite;
            render_params->tpage_abr = BLEND_ADD_QUARTER;
            render_params->flags = render_params->flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);
            position = effect->position;
            position->x.v = origin->x.v;
            position->y.v = origin->y.v;
            position->z.v = origin->z.v + (-0x400000);
            sprite = effect->sprite;
            sprite->scale_x = 0x1400 + effect_index * 0x200;
            sprite->scale_y = ONE + effect_index * 0x200;
            sprite->color.c.b = 0;
            sprite->color.c.g = 0;
            sprite->color.c.r = 0;
            sprite->depth_bias = 0;
            sprite->clut = CLUT_ID(DUNGEON_EFFECT_CLUT_X, DUNGEON_EFFECT_CLUT_Y);
            sprite->flags |= SPRITE_OWN_CLUT;
            select_record_entry_and_value(sprite, ribbon_sprite_entries, 0);
        }
        effect_index += 1;
    } while (effect_index < SPRITE_PULSE_LAYERS);
}
