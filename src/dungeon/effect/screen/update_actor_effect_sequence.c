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
    GpuRectBuffer init_data;
    ObjectNodeHeader *object;
    ObjectPosition *part;
    SpriteFrameState *effect;
    ScreenTransitionEffectBody *body;
    ScreenTransitionEffectBody *result;

    object = allocate_flagged_object_node(NODE_WITH_SPRITE);
    if (object != NULL) {
        init_data.words[0] = RECT_WORD(0x340, 0x100);
        init_data.words[1] = RECT_WORD(0x20, 0x20);
        draw_textured_ellipse(&shared_effect_ellipse_parameters, &init_data, 1, 0);

        part = object->position;
        object->update_callback = advance_linked_segment_flash;
        part->x.w.i = origin->x.w.i;
        part->y.w.i = origin->y.w.i;
        part->z.w.i = origin->z.w.i;

        effect = object->sprite;
        effect->source = screen_ellipse_effect_sprite_commands;
        effect->scale_x = effect->scale_y = ONE * 3 / 4;
        body = NODE_BODY(object);
        body->owner = NODE_HEADER(caster);
    }

    result = NULL;
    if (object != NULL) {
        result = NODE_BODY(object);
    }
    return result;
}
