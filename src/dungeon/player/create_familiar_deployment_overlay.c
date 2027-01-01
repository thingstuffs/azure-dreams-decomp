#include "dungeon/player.h"
#include "common.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "shared/slus_callbacks.h"
#include "shared/entity.h"
#include "shared/dungeon_moving_views.h"
#include "engine/graphics.h"

#include "dungeon/player/familiar_deployment_overlay.h"
#include "engine/node/allocation.h"
#include "engine/node/registration.h"

/* Create a sprite effect at the supplied position and attach it to its owner. */
void create_familiar_deployment_overlay(ActorRecord *owner_body, ObjectPosition *source_pos,
                                        SpriteFrameState *source_sprite) {
    ObjectNodeHeader *owner_node = NODE_HEADER(owner_body);
    SpriteFrameState *sprite;
    ObjectNodeHeader *effect;
    FamiliarDeploymentOverlayBody *effect_state;
    ObjectPosition *position;

    effect = alloc_list_node(NODE_ANIMATION | NODE_POSITION | NODE_EVICTABLE, &owner_node->next);
    if (effect != NULL) {
        position = effect->position;
        effect->update_callback = &update_familiar_deployment_overlay;
        position->x.w.i = source_pos->x.w.i;
        position->y.w.i = source_pos->y.w.i;
        position->z.w.i = source_pos->z.w.i;
        sprite = effect->sprite;
        sprite->animation_resource = source_sprite->animation_resource;
        sprite->scale_y = ONE;
        sprite->flags = SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        sprite->tpage_abr = BLEND_ADD;
        sprite->color.word = 0xF8F8F8;
        sprite->scale_x = 0;
        sprite->depth_bias = 4;
        sprite->flags |= SPRITE_UPLOAD_ALWAYS;
        set_sprite_animation_frame(sprite, 0xD0, 0, 2);
        register_node(effect, project_sprite_chain);
        effect_state = NODE_BODY(effect);
        effect_state->owner_sprite = source_sprite;
        effect_state->ticks_left = 16;
    }
}
