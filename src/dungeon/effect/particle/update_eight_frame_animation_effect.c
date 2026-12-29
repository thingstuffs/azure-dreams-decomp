#include "common.h"
#include "shared/object_node.h"
#include "shared/object_flags.h"
#include "dungeon/effect/particle.h"
#include "dungeon/effect/particle/particle_update_flag.h"




/* Values of ParticleCleanupEffectBody.frame. */
enum MirrorCell {
    MIRROR_CELL_TOP_LEFT = 0, /* Start the top row and advance one 32-pixel cell to the right */
    MIRROR_CELL_TOP_INNER_LEFT = 1, /* Advance from the second cell of the top row to the third */
    MIRROR_CELL_TOP_INNER_RIGHT = 2, /* Advance from the third cell of the top row to the rightmost cell */
    MIRROR_CELL_TOP_RIGHT = 3, /* Move three columns left and one row down to start the bottom row */
    MIRROR_CELL_BOTTOM_LEFT = 4, /* Advance from the first cell of the bottom row to the second */
    MIRROR_CELL_BOTTOM_INNER_LEFT = 5, /* Advance from the second cell of the bottom row to the third */
    MIRROR_CELL_BOTTOM_INNER_RIGHT = 6, /* Advance from the third cell of the bottom row to the rightmost cell */
    MIRROR_CELL_BOTTOM_RIGHT = 7, /* Return from the last cell to the top left and restart the eight-frame cycle */
};

/* Advances an eight-frame animation and flags expiration when its countdown ends. */
void update_eight_frame_animation_effect(ParticleCleanupEffectBody *anim_state, ObjectPosition *unused_position, SpriteFrameState *render_state) {
    s32 frame;
    particle_update_flag = 1; anim_state->timer--;
    render_state->scale_x = ONE * 2;
    render_state->scale_y = ONE * 2;
    if (anim_state->frame_delay == 0) {
        frame = anim_state->frame;
        anim_state->frame_delay = 0;
        switch (frame) {
        case MIRROR_CELL_TOP_LEFT:
        case MIRROR_CELL_TOP_INNER_LEFT:
        case MIRROR_CELL_TOP_INNER_RIGHT:
        case MIRROR_CELL_BOTTOM_LEFT:
        case MIRROR_CELL_BOTTOM_INNER_LEFT:
        case MIRROR_CELL_BOTTOM_INNER_RIGHT:
            anim_state->frame++;
            anim_state->part.rect.u0 += 0x20;
            break;
        case MIRROR_CELL_TOP_RIGHT:
            anim_state->frame += 1;
            anim_state->part.rect.u0 -= 0x60;
            anim_state->part.rect.v0 += 0x20;
            break;
        case MIRROR_CELL_BOTTOM_RIGHT:
            {
                u16 tex_u;
                s32 tex_v;
                tex_u = anim_state->part.rect.u0;
                tex_v = anim_state->part.rect.v0;
                anim_state->frame = MIRROR_CELL_TOP_LEFT;
                tex_u = tex_u - 0x60;
                tex_v = tex_v - 0x20;
                anim_state->part.rect.u0 = tex_u;
                anim_state->part.rect.v0 = tex_v;
            }
            break;
        }
    } else {
        anim_state->frame_delay++;
    }
    if (anim_state->timer > 0) {
        return;
    }
    NODE_MARK_REMOVE(anim_state);
}
