#include "slus.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_flags.h"
#include "records/Rec_D_80082E80.h"
#include "shared/object_node.h"
#include "dungeon/monster/naplass.h"

/* Moves the effect toward its target, shrinks it, and marks completion after the countdown. */
void update_shrinking_homing_effect(NaplassHomingParticleBody *effect, ObjectPosition *position, SpriteFrameState *sprite) {
    s32 x_delta;
    u16 frames_left;

    x_delta = effect->target_x - position->x.w.i;
    position->x.v = (s32) (position->x.v + ((x_delta / 4) << 0x10));
    position->y.v = (s32) (position->y.v + (((s32) (effect->target_y
        - position->y.w.i) / 4) << 0x10));
    position->z.v = (s32) (position->z.v + (((s32) (effect->target_z
        - position->z.w.i) / 4) << 0x10));
    advance_sprite_animation_and_textures(sprite);
    switch (effect->phase) {                              /* irregular */
    case 0:
        sprite->scale_x = sprite->scale_y = (sprite->scale_y - 0x80);
        effect->frames_left--;
        if ((s16)effect->frames_left <= 0) {
            effect->phase++;
            return;
        }
        return;
    case 1:
        NODE_MARK_REMOVE(effect);
        break;
    }
}
