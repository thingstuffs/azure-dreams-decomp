#include "common.h"
#include "shared/object_flags.h"
#include "m2c_compat.h"
#include "dungeon/effect/particle.h"
#include "dungeon/effect/particle/particle_update_flag.h"




/* Advances an eight-frame animation and flags expiration when its countdown ends. */
void update_eight_frame_animation_effect(ParticleCleanupEffectBody *anim_state, ObjectPosition *unused_arg, SpriteFrameState *render_state) {
    u16 ticks_left;
    s32 frame;
    s32 *page_base;

    ticks_left = anim_state->timer;
    particle_update_flag = 1;
    anim_state->timer = (u16) (ticks_left - 1);
    render_state->scale_x = 0x2000;
    render_state->scale_y = 0x2000;
    if (anim_state->frame_delay == 0) {
        frame = anim_state->frame;
        anim_state->frame_delay = 0;
        switch ((u32)frame) {
        case 0:
        case 1:
        case 2:
        case 4:
        case 5:
        case 6:
            anim_state->frame++;
            anim_state->part.u0 = (u8) (anim_state->part.u0 + 0x20);
            break;
        case 3:
            anim_state->frame += 1;
            anim_state->part.u0 -= 0x60;
            anim_state->part.v0 += 0x20;
            break;
        case 7:
            {
                u16 tex_u;
                s32 tex_v;
                tex_u = anim_state->part.u0;
                tex_v = anim_state->part.v0;
                anim_state->frame = 0;
                tex_u = tex_u - 0x60;
                tex_v = tex_v - 0x20;
                anim_state->part.u0 = tex_u;
                anim_state->part.v0 = tex_v;
            }
            break;
        }
    } else {
        anim_state->frame_delay = (s16) ((u16) anim_state->frame_delay + 1);
    }
    if ((s16) anim_state->timer > 0) {
        return;
    }
    /* BYTES: The node's flag halfword is updated through the two bytes before the body pointer. The node header member form changes the generated code. */
    (*(u16 *)((u8 *)anim_state + -2)) |= NODE_REMOVE;
    object_flag_block.flags = object_flag_block.flags | OBJECT_REMOVE_PENDING;
    return;
}
