#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/vector.h"
#include "engine/graphics.h"
#include "engine/scene.h"


/* sprite: only its flags are read here (SPRITE_ANIM_DONE); the rest goes on to transform_sprite_attachment_point. */

/* Gets the offset of a sprite's attachment point, or 64 above once the animation is done. Returns 0 while there is
 * neither. */
SpritePartCommand *get_sprite_attachment_offset(SpritePartCommand *records, SpriteFrameState *sprite, SVECTOR *out_vec, s16 record_id) {
    SVECTOR orientation;
    SpritePartCommand *record;

    record = find_flagged_record_by_id(records, record_id);
    if (record != NULL) {
        transform_sprite_attachment_point(sprite, record, &orientation);
        out_vec->vx = orientation.vx;
        out_vec->vy = orientation.vy;
        out_vec->vz = orientation.vz;
    } else if (sprite->flags & SPRITE_ANIM_DONE) {
        record = records;
        out_vec->vx = out_vec->vy = 0;
        out_vec->vz = -0x40;
    }
    return record;
}
