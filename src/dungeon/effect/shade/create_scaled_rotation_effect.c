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
ObjectNodeHeader *create_scaled_rotation_effect(DirectedMovementSpell *owner, ObjectPosition *origin) {
    s32 call_zero;
    s32 scale;
    SpriteFrameState *sprite;
    ScaledRotationEffectBody *effect_state;
    ObjectNodeHeader *effect;
    ObjectPosition *effect_data;
    void *effect_name;

    effect = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (effect != 0) {
        effect_state = NODE_BODY(effect);
        effect_name = random_variant_sprite_entries;
        effect->update_callback = update_color_cycling_spinning_sprite;
        effect_state->owner = owner;
        effect_state->elapsed_ticks = 0;
        call_zero = 0;
        effect_state->lifetime = owner->duration;

        sprite = effect->sprite;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
        sprite->clut = CLUT_ID(240, 503);
        sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        sprite->tpage_abr |= BLEND_ADD;
        sprite->flags |= SPRITE_OWN_CLUT;
        select_record_entry_and_value(sprite, effect_name, call_zero);

        sprite->angle_z = rand() % 4096;

        scale = 0x1400 / effect_state->lifetime;
        sprite->scale_x = sprite->scale_y = scale;
        register_node(effect, draw_linked_sprites_clipped);

        effect_data = effect->position;
        *effect_data = *origin;
        return effect;
    }
    return NULL;
}
