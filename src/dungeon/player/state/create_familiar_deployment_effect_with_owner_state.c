#include "common.h"
#include "dungeon/player/familiar_deployment_overlay.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "shared/tile_object.h"
#include "shared/slus_callbacks.h"
#include "shared/entity.h"
#include "shared/dungeon_moving_views.h"
#include "dungeon/player/state.h"
#include "engine/graphics.h"
#include "engine/node.h"

#include "engine/node/allocation.h"
#include "dungeon/player.h"

/* Creates a sprite effect at the supplied position and links it to its owner. */
void create_familiar_deployment_effect_with_owner_state(ActorRecord *owner_body, ObjectPosition *source_pos,
                                                        SpriteFrameState *source_sprite) {
    ObjectNodeHeader *owner_node = NODE_HEADER(owner_body);
    SpriteFrameState *sprite;
    ObjectNodeHeader *effect;
    ObjectPosition *position;
    FamiliarDeploymentOverlayBody *effect_state;

    effect = alloc_list_node(NODE_ANIMATION | NODE_POSITION | NODE_EVICTABLE, &owner_node->next);
    if (effect != NULL) {
        position = effect->position;
        effect->update_callback = &update_familiar_deployment_overlay;
        position->x.w.i = source_pos->x.w.i;
        position->y.w.i = source_pos->y.w.i;
        position->z.w.i = source_pos->z.w.i;
        sprite = effect->sprite;
        sprite->animation_resource = source_sprite->animation_resource;
        sprite->scale_x = sprite->scale_y = ONE;
        sprite->flags |= SPRITE_UPLOAD_ALWAYS;
        sprite->depth_bias = 4;
        if (reference_tile_object.flags & SPRITE_FLIP_X) {
            sprite->flags |= SPRITE_FLIP_X;
        }
        set_sprite_animation_frame(sprite, 0xCE, 0, 3);
        register_node(effect, project_sprite_chain);
        effect_state = NODE_BODY(effect);
        effect_state->owner_sprite = source_sprite;
        effect_state->ticks_left = 16;
        sprite->color.word = GPU_COLOR_WORD(GPU_POLY_FT4, COLOR_NEUTRAL);
        effect_state->overlay_variant = DEPLOY_OVERLAY_REMOVE_ON_SAVE;
    }
}
