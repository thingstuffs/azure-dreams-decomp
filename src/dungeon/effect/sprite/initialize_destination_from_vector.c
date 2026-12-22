#include "dungeon/effect/sprite/linked_object_chain.h"
#include "sdk/libgte.h"
#include "dungeon/effect/sprite.h"

/* Build the chain node's matrix from its selected rotation, translation and scale. */
void initialize_destination_from_vector(MATRIX *dest, LinkedSpriteFrame *frame) {
    VECTOR scale;

    RotMatrix(&frame->rotation, dest);
    scale.vx = frame->scale.vx;
    scale.vy = frame->scale.vy;
    scale.vz = frame->scale.vz;
    ScaleMatrix(dest, &scale);
    dest->t[0] = frame->translation.vx;
    dest->t[1] = frame->translation.vy;
    dest->t[2] = frame->translation.vz;
}
