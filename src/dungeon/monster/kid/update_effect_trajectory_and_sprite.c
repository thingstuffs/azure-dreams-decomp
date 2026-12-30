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
void update_effect_trajectory_and_sprite(BankEffectFadeBody *effect, ObjectPosition *position,
                                         SpriteFrameState *sprite) {
    VertexTransformRequest transform;
    SVECTOR transformed_position;
    s32 quarter_z;
    u16 offset_z;

    switch (effect->phase) {
    case KID_TRAIL_MOVE_AND_FADE:
        advance_sprite_animation_and_textures(sprite);
        if (sprite->flags & SPRITE_ANIM_DONE) {
            sprite->frame_index = 0;
            sprite->frame_ticks = 0;
        }
        sprite->color.word += 0xFFE7E7E8;
        if ((u8)sprite->color.word < 0x30U) {
            effect->phase++;
        }

        offset_z = effect->offset.vz + 10;
        quarter_z = (offset_z << 16) >> 18;
        effect->offset.vz = offset_z;
        effect->offset.vx = -(quarter_z * quarter_z) >> 4;

        transform.source = &effect->offset;
        transform.destination = &transformed_position;
        transform.rotation = effect->rotation;
        transform.translation = effect->origin;
        transform.count = 1;
        transform.rotation_mode = VERTEX_ROT_X_THEN_Y_THEN_Z;
        transform_rotated_vertices(&transform);
        position->x.w.i = transformed_position.vx;
        position->y.w.i = transformed_position.vy;
        position->z.w.i = transformed_position.vz;

        break;
    case KID_TRAIL_REMOVE:
        NODE_MARK_REMOVE(effect);
        break;
    }
}
