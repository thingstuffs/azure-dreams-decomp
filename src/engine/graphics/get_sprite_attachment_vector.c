#include "shared/sprite_part_command.h"
#include "common.h"
#include "shared/sprite_frame_state.h"

#include "engine/graphics.h"
#include "engine/scene.h"

/* Gets the sprite's attachment point entry_id into out_vec; without one, gives (0, 0, -64) once the animation is
 * done, else returns 0 and leaves out_vec. */
SpritePartCommand *get_sprite_attachment_vector(SpritePartCommand *table, SpriteFrameState *sprite, SVECTOR *out_vec,
                                                s16 entry_id) {
    SVECTOR vector;
    u16 part_index_offset;
    SpritePartCommand *entry;

    entry = find_last_sprite_attachment_by_id(table, entry_id, &part_index_offset);
    if (entry != NULL) {
        transform_sprite_attachment_point(sprite, entry, &vector);
        out_vec->vx = vector.vx;
        out_vec->vy = vector.vy;
        out_vec->vz = vector.vz;
    } else if (sprite->flags & SPRITE_ANIM_DONE) {
        entry = table;
        out_vec->vx = out_vec->vy = 0;
        out_vec->vz = -64;
    }
    return entry;
}
