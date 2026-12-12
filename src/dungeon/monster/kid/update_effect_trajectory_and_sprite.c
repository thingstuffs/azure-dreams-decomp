#include "common.h"
#include "slus/imports.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_flags.h"
#include "records/Rec_D_80082E80.h"
#include "shared/dungeon_moving_views.h"
#include "dungeon/effect/particle.h"
#include "shared/object_node.h"
#include "dungeon/monster/kid.h"
#include "dungeon/effect/particle/vertex_transform.h"

/* Update the effect trajectory and sprite, then flag completion when its animation ends. */
void update_effect_trajectory_and_sprite(KidTrailParticleBody *effect_arg, MovingPosition *position, SpriteFrameState *sprite_arg)
{
    KidTrailParticleBody *effect = effect_arg;
    VertexTransformRequest transform;
    SVECTOR transformed_position;
    s16 state;
    s32 quarter_angle;
    u16 angle;
    SpriteFrameState *sprite = sprite_arg;

    state = ((s16)effect->phase);
    switch (state) {
    case 0:
        advance_sprite_animation_and_textures(sprite);
        if (sprite->flags & 0x6000) {
            sprite->frame_index = 0;
            sprite->frame_ticks = 0;
        }
        sprite->color.word += 0xFFE7E7E8;
        if ((u8)sprite->color.word < 0x30U) {
            effect->phase++;
        }

        angle = effect->angle + 10;
        quarter_angle = (s32)(angle << 16) >> 18;
        effect->angle = angle;
        effect->vertex_y = (u16)(-(quarter_angle * quarter_angle) >> 4);

        transform.source = &effect->vertex_y;
        transform.destination = &transformed_position;
        transform.rotation = effect->rotation;
        transform.translation = effect->translation;
        transform.count = 1;
        transform.rotation_mode = 1;
        transform_rotated_vertices(&transform);
        position->x = transformed_position.vx;
        position->y = transformed_position.vy;
        position->z = transformed_position.vz;

        break;
    case 1:
        NODE_HEADER(effect)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        break;
    }
}
