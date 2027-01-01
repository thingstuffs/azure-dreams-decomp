#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/vector.h"
#include "engine/graphics.h"
#include "engine/scene.h"

/* Get the attachment offset. If the point is missing, use 64 units above the sprite when the animation loops or
 * ends, otherwise return null. */
SpritePartCommand *get_sprite_attachment_offset(SpritePartCommand *records, SpriteFrameState *sprite, SVECTOR *out_vec,
                                                s16 record_id) {
    SVECTOR attachment_point;
    SpritePartCommand *record;

    record = find_first_sprite_attachment_by_id(records, record_id);
    if (record != NULL) {
        transform_sprite_attachment_point(sprite, record, &attachment_point);
        out_vec->vx = attachment_point.vx;
        out_vec->vy = attachment_point.vy;
        out_vec->vz = attachment_point.vz;
    } else if (sprite->flags & SPRITE_ANIM_DONE) {
        record = records;
        out_vec->vx = out_vec->vy = 0;
        out_vec->vz = -64;
    }
    return record;
}
