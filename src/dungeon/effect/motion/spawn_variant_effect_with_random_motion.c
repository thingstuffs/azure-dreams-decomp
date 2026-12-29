#include "shared/object_node.h"
#include "dungeon/effect.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/game_work.h"
#include "shared/slus_callbacks.h"
#include "dungeon/effect/motion.h"
#include "dungeon/effect/motion/variant_effect_with_random_motion.h"
#include "dungeon/effect/motion/variant_sprite_commands.h"
#include "sdk/libc.h"
#include "sdk/libgte.h"
#include "engine/node.h"
#include "slus.h"




#include "shared/sprite_source.h"
#include "dungeon/data.h"

enum {
    RANDOM_MOTION_SCATTER = 0,
    RANDOM_MOTION_DIAGONAL_NEGATIVE_OFFSET = 1,
    RANDOM_MOTION_DIAGONAL_POSITIVE_OFFSET = 2,
    RANDOM_MOTION_ALONG_VIEW = 3,
    RANDOM_MOTION_AGAINST_VIEW = 4
};

/* Spawns an effect at the given position with variant-specific graphics and randomized motion. */
void spawn_variant_effect_with_random_motion(s32 pos_x, s32 pos_y, s32 pos_z, u32 variant) {
    GameView *view = &g_game_work.view;
    s32 velocity_y;
    SpriteFrameState *sprite;
    ObjectPosition *motion;
    VariantEffectWithRandomMotionBody *effect_data;
    ObjectNodeHeader *effect;

    effect = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (effect == NULL) {
        return;
    }
    effect->update_callback = &update_scattered_particle;
    register_node(effect, project_sprite_chain);
    motion = effect->position;
    motion->x.w.i = pos_x;
    effect_data = NODE_BODY(effect);
    motion->y.w.i = pos_y;
    motion->z.w.i = pos_z;
    sprite = effect->sprite;
    switch (variant) {
    case RANDOM_MOTION_SCATTER:
        motion->velocity_x.w.i = (rand() & 0x1F) - 0x10;
        motion->velocity_y.w.i = (rand() & 0x1F) - 0x10;
        motion->velocity_z.w.i = -8 - (rand() & 0x1F);
        effect_data->sprite_entries = random_motion_sprite_data_c;
        select_record_entry_and_value(sprite, &random_motion_sprite_data_c, 0);
        break;
    case RANDOM_MOTION_DIAGONAL_NEGATIVE_OFFSET:
        sprite->source = random_motion_variant_1_sprite_commands;
        motion->velocity_z.w.i = -0x10 - (rand() & 0xF);
        motion->velocity_x.v = (rcos(view->camera_rotation.parts.viewAngle - 0x300) << 7);
        motion->velocity_y.v = (rsin(view->camera_rotation.parts.viewAngle - 0x300) << 7);
        effect_data->fade_color = 1;
        break;
    case RANDOM_MOTION_DIAGONAL_POSITIVE_OFFSET:
        sprite->source = random_motion_variant_2_sprite_commands;
        motion->velocity_z.w.i = -8 - (rand() & 0xF);
        motion->velocity_x.v = (rcos(view->camera_rotation.parts.viewAngle + 0x500) << 7);
        motion->velocity_y.v = (rsin(view->camera_rotation.parts.viewAngle + 0x500) << 7);
        effect_data->fade_color = 1;
        break;
    case RANDOM_MOTION_ALONG_VIEW:
        effect_data->sprite_entries = random_motion_sprite_data_a;
        select_record_entry_and_value(sprite, &random_motion_sprite_data_a, 0);
        motion->velocity_x.v = (rcos(view->camera_rotation.parts.viewAngle) << 7);
        velocity_y = rsin(view->camera_rotation.parts.viewAngle) << 7;
        motion->velocity_y.v = velocity_y;
        motion->velocity_z.w.i = -0xC - (rand() & 0xF);
        break;
    case RANDOM_MOTION_AGAINST_VIEW:
        effect_data->sprite_entries = random_motion_sprite_data_b;
        select_record_entry_and_value(sprite, &random_motion_sprite_data_b, 0);
        motion->velocity_x.v = ((0 - rcos(view->camera_rotation.parts.viewAngle)) << 7);
        velocity_y = (0 - rsin(view->camera_rotation.parts.viewAngle)) << 7;
        motion->velocity_y.v = velocity_y;
        motion->velocity_z.w.i = -0xC - (rand() & 0xF);
    }
    sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
    sprite->scale_x = sprite->scale_y = ONE;
    effect_data->angle_x_step = (rand() & 0x1FF) - 0x100;
    effect_data->angle_y_step = (rand() & 0x1FF) - 0x100;
    effect_data->lifetime = (rand() & 0x1F) + 0x20;
}
