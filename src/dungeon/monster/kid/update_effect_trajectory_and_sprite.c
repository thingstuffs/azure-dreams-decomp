#include "common.h"
#include "slus/imports.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_flags.h"
#include "shared/dungeon_moving_views.h"
#include "dungeon/effect/particle.h"
#include "shared/object_node.h"
#include "dungeon/monster/kid.h"
#include "dungeon/effect/particle/vertex_transform.h"

/* Move Kid's trail particle along its arc while looping and fading it, then mark it for removal once it has faded. */
void update_effect_trajectory_and_sprite(KidTrailParticleBody *effect, ObjectPosition *position, SpriteFrameState *sprite)
{
    VertexTransformRequest transform;
    SVECTOR transformed_position;
    s32 quarter_angle;
    u16 angle;

    switch (effect->phase) {
    case 0:
        advance_sprite_animation_and_textures(sprite);
        if (sprite->flags & SPRITE_ANIM_DONE) {
            sprite->frame_index = 0;
            sprite->frame_ticks = 0;
        }
        sprite->color.word += 0xFFE7E7E8;
        if ((u8)sprite->color.word < 0x30U) {
            effect->phase++;
        }

        angle = effect->vertex_z + 10;
        quarter_angle = (angle << 16) >> 18;
        effect->vertex_z = angle;
        effect->vertex_x = -(quarter_angle * quarter_angle) >> 4;

        transform.source = &effect->vertex_x;
        transform.destination = &transformed_position;
        transform.rotation = effect->rotation;
        transform.translation = effect->translation;
        transform.count = 1;
        transform.rotation_mode = 1;
        transform_rotated_vertices(&transform);
        position->x.w.i = transformed_position.vx;
        position->y.w.i = transformed_position.vy;
        position->z.w.i = transformed_position.vz;

        break;
    case 1:
        NODE_MARK_REMOVE(effect);
        break;
    }
}
