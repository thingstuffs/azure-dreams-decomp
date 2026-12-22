#include "dungeon/monster/baloon.h"
#include "slus.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "records/Rec_D_80082E80.h"
#include "sdk/libc.h"
#include "dungeon/effect/particle.h"

/* Scale effect channels by remaining lifetime, randomize flags, and mark expiration. */
void update_flickering_layer_sprite(LayeredSpritePulseBody *effect_data, void *unused, SpriteFrameState *effect) {
    s16 selected_channel;
    s32 channel_1_scale;
    s32 channel_2_scale;
    s32 channel_0_scale;

    selected_channel = func_80167088(3);
    channel_2_scale = 0x20;
    channel_1_scale = 0x20;
    effect_data->bright_channel = selected_channel;
    channel_0_scale = 0x20;
    if (selected_channel == 0) {
        channel_0_scale = 0x50;
    }
    if (selected_channel == 1) {
        channel_1_scale = 0x50;
    }
    if (selected_channel == 2) {
        channel_2_scale = 0x50;
    }
    effect->color.c.r = (s8) ((s32) (channel_0_scale * effect_data->ticks_remaining) / (s16) effect_data->total_ticks);
    effect->color.c.g = (s8) ((s32) (channel_1_scale * effect_data->ticks_remaining) / (s16) effect_data->total_ticks);
    effect->color.c.b = (s8) ((s32) (channel_2_scale * effect_data->ticks_remaining) / (s16) effect_data->total_ticks);
    effect_data->ticks_remaining = (s16) ((u16) effect_data->ticks_remaining - 1);
    if (rand() & 1) {
        effect->flags = (u16) (effect->flags | SPRITE_FLIP_X);
    } else {
        effect->flags = (u16) (effect->flags & ~SPRITE_FLIP_X);
    }
    if (rand() & 1) {
        effect->flags = (u16) (effect->flags | SPRITE_FLIP_Y);
    } else {
        effect->flags = (u16) (effect->flags & ~SPRITE_FLIP_Y);
    }
    advance_sprite_animation_and_textures(effect);
    if (effect_data->ticks_remaining <= 0) {
        NODE_HEADER(effect_data)->flags |= NODE_REMOVE;
        object_flag_block.flags = object_flag_block.flags | OBJECT_REMOVE_PENDING;
    }
}
