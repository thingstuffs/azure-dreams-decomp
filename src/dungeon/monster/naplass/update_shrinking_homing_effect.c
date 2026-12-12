#include "slus.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_flags.h"
#include "m2c_compat.h"
#include "records/Rec_D_80082E80.h"
#include "shared/object_node.h"
#include "dungeon/monster/naplass.h"

/* Moves the effect toward its target, shrinks it, and marks completion after the countdown. */
void update_shrinking_homing_effect(NaplassHomingParticleBody *effect, ObjectPosition *position, SpriteFrameState *transform) {
    s16 phase;
    s32 x_delta;
    u16 scale;
    u16 frames_left;

    x_delta = effect->target_x - position->x.w.i;
    position->x.v = (s32) (position->x.v + ((x_delta / 4) << 0x10));
    position->y.v = (s32) (position->y.v + (((s32) (effect->target_y
        - position->y.w.i) / 4) << 0x10));
    position->z.v = (s32) (position->z.v + (((s32) (effect->target_z
        - position->z.w.i) / 4) << 0x10));
    advance_sprite_animation_and_textures(transform);
    phase = effect->phase;
    switch (phase) {                              /* irregular */
    case 0:
        scale = transform->scale_y - 0x80;
        transform->scale_y = scale;
        transform->scale_x = scale;
        frames_left = effect->frames_left - 1;
        effect->frames_left = frames_left;
        if ((frames_left << 0x10) <= 0) {
            effect->phase = (s16) ((u16) effect->phase + 1);
            return;
        }
        return;
    case 1:
        NODE_HEADER(effect)->flags |= 0x8000;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        break;
    }
}
