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
#include "dungeon/effect.h"






/* Creates an effect with randomized rotation, owner-dependent scale, and copied instance data. */
ObjectNodeHeader *create_scaled_rotation_effect(DirectedMovementSpell *owner, ObjectPosition *origin) {
    s32 entry_index;
    s32 scale;
    SpriteFrameState *sprite;
    ScaledRotationEffectBody *effect_state;
    ObjectNodeHeader *effect;
    ObjectPosition *position;
    SpriteSourceEntry *sprite_entries;

    effect = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (effect != 0) {
        effect_state = NODE_BODY(effect);
        sprite_entries = random_variant_sprite_entries;
        effect->update_callback = update_color_cycling_spinning_sprite;
        effect_state->owner = owner;
        effect_state->elapsed_ticks = 0;
        entry_index = 0;
        effect_state->lifetime = owner->duration;

        sprite = effect->sprite;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
        sprite->clut = CLUT_ID(DUNGEON_EFFECT_CLUT_X, DUNGEON_EFFECT_CLUT_Y);
        sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        sprite->tpage_abr |= BLEND_ADD;
        sprite->flags |= SPRITE_OWN_CLUT;
        select_record_entry_and_value(sprite, sprite_entries, entry_index);

        sprite->angle_z = rand() % 4096;

        scale = 0x1400 / effect_state->lifetime;
        sprite->scale_x = sprite->scale_y = scale;
        register_node(effect, draw_linked_sprites_clipped);

        position = effect->position;
        *position = *origin;
        return effect;
    }
    return NULL;
}
