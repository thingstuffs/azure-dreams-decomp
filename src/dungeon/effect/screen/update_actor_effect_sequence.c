#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/dungeon_moving_views.h"


#include "dungeon/effect/screen.h"
#include "dungeon/effect/screen/menu.h"

/* Draws the ellipse texture and creates its sprite at the origin, linked to the caster. Returns the effect's body, or
 * NULL. */
ScreenTransitionEffectBody *create_screen_ellipse_effect(ObjectPosition *origin, ActorRecord *caster) {
    GpuRectBuffer rect;
    ObjectNodeHeader *object;
    ObjectPosition *position;
    SpriteFrameState *sprite;
    ScreenTransitionEffectBody *body;
    ScreenTransitionEffectBody *result;

    object = allocate_flagged_object_node(NODE_WITH_SPRITE);
    if (object != NULL) {
        rect.words[0] = RECT_WORD(0x340, 0x100);
        rect.words[1] = RECT_WORD(0x20, 0x20);
        draw_textured_ellipse(&shared_effect_ellipse_parameters, &rect, ELLIPSE_CLEAR_RECT, ELLIPSE_OPAQUE);

        position = object->position;
        object->update_callback = advance_linked_segment_flash;
        position->x.w.i = origin->x.w.i;
        position->y.w.i = origin->y.w.i;
        position->z.w.i = origin->z.w.i;

        sprite = object->sprite;
        sprite->source = screen_ellipse_effect_sprite_commands;
        sprite->scale_x = sprite->scale_y = ONE * 3 / 4;
        body = NODE_BODY(object);
        body->owner = NODE_HEADER(caster);
    }

    result = NULL;
    if (object != NULL) {
        result = NODE_BODY(object);
    }
    return result;
}
