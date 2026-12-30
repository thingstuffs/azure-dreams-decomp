#include "shared/object_node.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/slus_callbacks.h"
#include "engine/node.h"
#include "engine/graphics.h"

#include "dungeon/monster/cyclone.h"
#include "shared/direction.h"

/* Creates a Cyclone effect sprite with the palette for its facing, one XY velocity step ahead of the given position.
 * Returns it, or 0 if no node. */
ObjectNodeHeader *create_offset_directional_effect(ActorRecord *body, ObjectPosition *position,
                                                   SpriteFrameState *source_sprite) {
    ObjectNodeHeader *effect;
    DirectionalClutEffectBody *direction_state;
    SpriteFrameState *sprite;
    ObjectPosition *effect_position;
    s16 angle;
    s32 angle_copy;

    effect = alloc_flagged_object_node(NODE_WITH_ANIMATION | NODE_EVICTABLE);
    if (effect != NULL) {
        effect->update_callback = &update_cyclone_frame_effect;
        register_node(effect, project_sprite_chain);
        angle = body->creature.facing;
        direction_state = NODE_BODY(effect);
        angle_copy = angle;
        direction_state->direction_index = (angle % ANGLE_FULL_TURN) >> DIRECTION_SHIFT;
        direction_state->base_clut = body->tail.scratch.cyclone.base_clut;
        sprite = effect->sprite;
        sprite->animation_resource = source_sprite->animation_resource;
        sprite->flags |= SPRITE_OWN_CLUT;
        sprite->clut = direction_state->base_clut + ((direction_state->direction_index + 6) % 8);
        sprite->color.word = COLOR_NEUTRAL;
        sprite->scale_x = sprite->scale_y = ONE;
        sprite->depth_bias = 1;
        sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        sprite->tpage_abr |= BLEND_ADD;
        select_sprite_entry(sprite, 0x31, 0);
        effect_position = effect->position;
        *effect_position = *position;
        effect_position->x.v += effect_position->velocity_x.v;
        effect_position->y.v += effect_position->velocity_y.v;
        return effect;
    }
    return NULL;
}
