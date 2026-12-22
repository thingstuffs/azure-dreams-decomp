#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/vector.h"
#include "engine/graphics.h"
#include "engine/scene.h"


/* sprite: only its flags are read here (SPRITE_ANIM_DONE); the rest goes on to transform_sprite_attachment_point. */

/* Compute orientation from a matching record, or reset it when the sprite's animation is done. */
SpriteAttachmentEntry *resolve_record_orientation_or_fallback(SpriteAttachmentEntry *records, SpriteFrameState *sprite, SVECTOR *out_vec, s16 record_id) {
    SVECTOR orientation;
    SpriteAttachmentEntry *record;

    record = find_flagged_record_by_id(records, record_id);
    if (record != NULL) {
        transform_sprite_attachment_point(sprite, record, &orientation);
        out_vec->vx = orientation.vx;
        out_vec->vy = orientation.vy;
        out_vec->vz = orientation.vz;
    } else if (sprite->flags & SPRITE_ANIM_DONE) {
        record = records;
        out_vec->vx = out_vec->vy = 0;
        out_vec->vz = (s16)-0x40;
    }
    return record;
}
