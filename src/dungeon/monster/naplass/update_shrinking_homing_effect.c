#include "slus.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "dungeon/monster/naplass.h"

/* Moves the effect toward its target, shrinks it, and marks completion after the countdown. */
void update_shrinking_homing_effect(NaplassHomingParticleBody *effect, ObjectPosition *position,
                                    SpriteFrameState *sprite) {
    s32 x_delta;

    x_delta = effect->target_x - position->x.w.i;
    position->x.v += (x_delta / 4) << 16;
    position->y.v += ((effect->target_y - position->y.w.i) / 4) << 16;
    position->z.v += ((effect->target_z - position->z.w.i) / 4) << 16;
    advance_sprite_animation_and_textures(sprite);
    switch (effect->phase) {
    case NAPLASS_PARTICLE_SHRINK:
        sprite->scale_x = sprite->scale_y = (sprite->scale_y - 0x80);
        effect->frames_left--;
        if (effect->frames_left <= 0) {
            effect->phase++;
            return;
        }
        return;
    case NAPLASS_PARTICLE_REMOVE:
        NODE_MARK_REMOVE(effect);
        break;
    }
}
