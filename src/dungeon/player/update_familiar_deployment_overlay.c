#include "common.h"
#include "dungeon/player/familiar_deployment_overlay.h"
#include "shared/object_node.h"
#include "shared/tile_object.h"
#include "shared/object_flags.h"
#include "dungeon/player.h"
#include "engine/graphics.h"
#include "dungeon/data.h"



enum DeploymentOverlayState {
    DEPLOY_OVERLAY_GROW = 0,
    DEPLOY_OVERLAY_WAIT_SAVE = 1,
    DEPLOY_OVERLAY_SHRINK = 2,
    DEPLOY_OVERLAY_REMOVE = 3,
};

/* Updates an object's scale and brightness through its transition modes. */
void update_familiar_deployment_overlay(FamiliarDeploymentOverlayBody *body, ObjectPosition *unused_position, SpriteFrameState *sprite_data) {
    u16 grow_scale;
    u16 scale_or_ticks;
    u8 dimmed_brightness;
    u8 brightness;

    step_actor_animation(sprite_data, body->animation_index + 2);
    if (reference_tile_object.flags & SPRITE_FLIP_X) {
        sprite_data->flags |= SPRITE_FLIP_X;
    } else {
        sprite_data->flags &= ~SPRITE_FLIP_X;
    }
    switch ((s16)body->mode) {
    case DEPLOY_OVERLAY_GROW:
        grow_scale = sprite_data->scale_x;
        sprite_data->scale_x = grow_scale + ((s32)(0x1000 - grow_scale) / 4);
        body->ticks_left--;
        if ((s16)body->ticks_left <= 0) {
            sprite_data->scale_x = 0x1000;
            body->mode++;
        }
        return;
    case DEPLOY_OVERLAY_WAIT_SAVE:
        if (body->animation_index == 0) {
            brightness = sprite_data->color.c.r;
            if (brightness >= 0x81U) {
                dimmed_brightness = brightness - 8;
                sprite_data->color.c.r = dimmed_brightness;
                sprite_data->color.c.b = dimmed_brightness;
                sprite_data->color.c.g = dimmed_brightness;
            }
        }
        if ((s32)body->owner_sprite->frameTable != (s32)&familiar_save_frames) {
            return;
        }
        if (body->animation_index == 0) {
            scale_or_ticks = 8;
            body->ticks_left = scale_or_ticks; body->mode++;
            return;
        }
        NODE_HEADER(body)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        return;
    case DEPLOY_OVERLAY_SHRINK:
        scale_or_ticks = sprite_data->scale_x;
        sprite_data->scale_x = scale_or_ticks + ((s32)(0 - scale_or_ticks) / 4);
        body->ticks_left--;
        if ((s16)body->ticks_left <= 0) {
            sprite_data->scale_x = 0;
            body->mode++;
        }
        return;
    case DEPLOY_OVERLAY_REMOVE:
        NODE_HEADER(body)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        return;
    }
}
