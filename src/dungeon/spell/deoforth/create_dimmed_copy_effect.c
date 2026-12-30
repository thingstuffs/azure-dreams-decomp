#include "shared/object_node.h"
#include "engine/graphics.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "slus.h"
#include "engine/node.h"
#include "dungeon/effect/shade.h"
#include "dungeon/effect/shade/color_cycling_sprite_burst.h"
#include "dungeon/data.h"

/* Creates a see-through quad at the given position, at 5/4 scale, with a sprite's angle and each lit colour channel
 * set to 0xC0. Returns it, or null. */
ObjectNodeHeader *create_dimmed_copy_effect(ColorCyclingBurstEffect *source, ObjectPosition *origin,
                                            SpriteFrameState *visual_template) {
    u16 angle;
    s32 (*draw_callback)(void *, struct ObjectPosition *, SpriteFrameState *);
    SpriteFrameState *visual;
    ObjectNodeHeader *object;
    DimmedCopyBody *object_state;

    object = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (object != NULL) {
        object->update_callback = update_fading_drift_effect;
        object_state = NODE_BODY(object);
        object_state->owner = source->owner;
        object_state->elapsed_ticks = 0;
        object_state->unk_06 = 0;
        visual = object->sprite;
        visual->color.word = visual_template->color.word;
        if ((u8)visual->color.word != 0) {
            visual->color.c.r = 0xC0;
        }
        if (visual->color.c.g != 0) {
            visual->color.c.g = 0xC0;
        }
        if (visual->color.c.b != 0) {
            visual->color.c.b = 0xC0;
        }
        visual->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        visual->tpage_abr |= BLEND_ADD_QUARTER;
        select_record_entry_and_value(visual, item_projectile_frames, 0);
        draw_callback = draw_linked_sprites_clipped;
        angle = visual_template->angle_z;
        visual->scale_x = visual->scale_y = ONE * 5 / 4;
        visual->angle_z = angle;
        register_node(object, draw_callback);
        *object->position = *origin;
        return object;
    }
    return NULL;
}
