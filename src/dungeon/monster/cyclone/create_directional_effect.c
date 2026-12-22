#include "shared/object_node.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/slus_callbacks.h"
#include "engine/node.h"
#include "engine/graphics.h"


#include "dungeon/monster/cyclone.h"

/* Creates a directional effect and initializes its sprite and offset position. */
ObjectNodeHeader *create_directional_effect(ActorRecord *body, ObjectPosition *initial_motion, SpriteFrameState *render_source) {
    ObjectNodeHeader *effect;
    DirectionalClutEffectBody *direction_state;
    SpriteFrameState *sprite;
    ObjectPosition *motion;
    s16 angle;
    s32 biased_angle;

    effect = allocate_flagged_object_node(0x312);
    if (effect != NULL) {
        effect->update_callback = &D_801751C4;
        register_node(effect, project_sprite_chain);
        angle = body->facing;
        direction_state = NODE_BODY(effect);
        biased_angle = angle;
        direction_state->direction_index = (s16) (((angle % 4096) << 0x10) >> 0x19);
        direction_state->base_clut = body->tail.scratch.cyclone.base_clut;
        sprite = effect->sprite;
        sprite->animation_resource = render_source->animation_resource;
        sprite->flags |= SPRITE_OWN_CLUT;
        sprite->clut = direction_state->base_clut + ((direction_state->direction_index + 6) % 8);
        sprite->color.word = 0x808080;
        sprite->scale_y = 0x1000;
        sprite->scale_x = 0x1000;
        sprite->depth_bias = -1;
        sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        sprite->tpage_abr |= 0x20;
        select_sprite_entry(sprite, 0x30, 0);
        motion = effect->position;
        *motion = *initial_motion;
        motion->x.v += motion->velocity_x.v;
        motion->y.v += motion->velocity_y.v;
        return effect;
    }
    return 0;
}
