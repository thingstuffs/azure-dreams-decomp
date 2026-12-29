#include "common.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "shared/slus_callbacks.h"
#include "engine/node.h"

#include "engine/node/allocation.h"
#include "shared/entity.h"
#include "dungeon/effect/sprite.h"
#include "dungeon/effect/screen.h"
#include "dungeon/data.h"
#include "shared/direction.h"

/* Create a sprite at the owner's position at 2.5 times normal size. Save the supplied angle and rotate the sprite a
 * quarter turn beyond it. */
void create_owner_positioned_sprite(ObjectNodeHeader *owner, s16 angle) {
    GpuRectBuffer rect;
    ObjectNodeHeader *spawned;
    SpriteFrameState *sprite;
    OwnerPositionedSpriteBody *tail;

    spawned = allocate_list_node(NODE_WITH_SPRITE | NODE_EVICTABLE, &owner->next);
    if (spawned != 0) {
        spawned->update_callback = D_80025AC4;
        register_node(spawned, project_sprite_chain);
        spawned->position->x.w.i = owner->position->x.w.i;
        spawned->position->y.w.i = owner->position->y.w.i;
        spawned->position->z.w.i = owner->position->z.w.i;
        sprite = spawned->sprite;
        sprite->source = screen_effect_sprite_entries;
        sprite->scale_x = sprite->scale_y = ONE * 5 / 2;
        sprite->depth_bias = 8;
        sprite->angle_z = angle + ANGLE_QUARTER_TURN;
        tail = NODE_BODY(spawned);
        sprite->color.word = COLOR_NEUTRAL;
        tail->owner = owner;
        tail->angle = angle;
        rect.words[0] = RECT_WORD(0x340, 0x140);
        rect.words[1] = RECT_WORD(0x20, 0x20);
        draw_textured_ellipse(owner_positioned_sprite_ellipse_parameters, &rect, ELLIPSE_KEEP_RECT, ELLIPSE_OPAQUE);
        draw_textured_ellipse(owner_positioned_sprite_offset_ellipse_parameters, &rect, ELLIPSE_CLEAR_RECT,
                              ELLIPSE_OPAQUE);
    }
}
