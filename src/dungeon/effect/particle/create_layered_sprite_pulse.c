#include "shared/object_node.h"
#include "dungeon/effect/sprite/create_coordinate_sprite_effect.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/slus_callbacks.h"
#include "shared/entity.h"

#include "records/Rec_D_80082E80.h"
#include "dungeon/effect/particle.h"
#include "engine/node.h"
#include "slus.h"


/* Creates sixteen effects at the given position with increasing sprite scales. */
void create_layered_sprite_pulse(ObjectPosition *origin) {
    s16 scale_x;
    s16 scale_y;
    s32 effect_index;
    s16 initial_ticks;
    void (*update)(LayeredSpritePulseBody *, void *, SpriteFrameState *);
    SpriteFrameState *render_params;
    ObjectPosition *position;
    SpriteFrameState *sprite;
    ObjectNodeHeader *effect;
    LayeredSpritePulseBody *effect_state;

    effect_index = 0;
    initial_ticks = 0xE;
    update = update_flickering_layer_sprite;
    scale_y = 0x1000;
    scale_x = 0x1400;
    do {
        effect = allocate_flagged_object_node(0x212);
        if (effect != NULL) {
            effect_state = NODE_BODY(effect);
            effect_state->ticks_remaining = initial_ticks;
            effect_state->total_ticks = initial_ticks;
            effect->update_callback = update;
            register_node(effect, project_sprite_chain);
            render_params = effect->sprite;
            render_params->tpage_abr = 0x60;
            render_params->flags = (u16) (render_params->flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS));
            position = effect->position;
            position->x.v = (s32) origin->x.v;
            position->y.v = (s32) origin->y.v;
            position->z.v = (s32) (origin->z.v + 0xFFC00000);
            sprite = effect->sprite;
            sprite->scale_x = scale_x;
            sprite->scale_y = scale_y;
            sprite->color.c.b = 0;
            sprite->color.c.g = 0;
            sprite->color.c.r = 0;
            sprite->depth_bias = 0;
            sprite->clut = 0x7DCF;
            sprite->flags = (u16) (sprite->flags | SPRITE_OWN_CLUT);
            select_record_entry_and_value(sprite, ribbon_sprite_entries, 0);
        }
        scale_y += 0x200;
        effect_index += 1;
        scale_x += 0x200;
    } while (effect_index < 0x10);
}
