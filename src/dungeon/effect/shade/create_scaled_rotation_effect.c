#include "shared/object_node.h"
#include "engine/graphics.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "sdk/libc.h"
#include "slus.h"
#include "engine/node.h"
#include "dungeon/effect/sprite.h"
#include "dungeon/effect/shade.h"
#include "dungeon/data.h"






/* Creates an effect with randomized rotation, owner-dependent scale, and copied instance data. */
s32 create_scaled_rotation_effect(DirectedMovementSpell *owner, ObjectPosition *initial_data) {
    s32 call_zero;
    void *handler;
    s32 scale;
    s32 random_value;
    s32 biased_random;
    SpriteFrameState *sprite;
    ScaledRotationEffectBody *effect_state;
    ObjectNodeHeader *effect;
    ObjectPosition *effect_data;
    void *effect_name;

    effect = allocate_flagged_object_node(0x212);
    if (effect != 0) {
        handler = D_80025098;
        effect_state = NODE_BODY(effect);
        effect_name = random_variant_sprite_entries;
        effect->update_callback = handler;
        effect_state->owner = owner;
        effect_state->elapsed_ticks = 0;
        call_zero = 0;
        effect_state->lifetime = owner->duration;

        sprite = effect->sprite;
        sprite->color.c.b = 0x80;
        sprite->color.c.g = 0x80;
        sprite->color.c.r = 0x80;
        sprite->clut = 0x7DCF;
        sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        sprite->tpage_abr |= 0x20;
        sprite->flags |= SPRITE_OWN_CLUT;
        select_record_entry_and_value(sprite, effect_name, call_zero);

        biased_random = rand();
        random_value = biased_random;
        if (random_value < 0) {
            biased_random = random_value + 0xFFF;
        }
        sprite->angle_z = (random_value % 4096);

        scale = 0x1400 / effect_state->lifetime;
        sprite->scale_y = scale;
        sprite->scale_x = scale;
        register_node(effect, draw_linked_sprites_clipped);

        effect_data = effect->position;
        *effect_data = *initial_data;
        return (s32)effect;
    }
    return 0;
}
