#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/dungeon_moving_views.h"

#ifndef NULL
#define NULL 0
#endif

#include "dungeon/effect/screen.h"
extern struct DungeonParameters shared_effect_ellipse_parameters;

/* Allocate and initialize an effect object from the supplied part data. */
ScreenTransitionEffectBody *create_screen_ellipse_effect(ObjectPosition *source_part, ActorRecord *caster) {
    GpuRectBuffer init_data;
    ObjectNodeHeader *object;
    ObjectPosition *part;
    SpriteFrameState *effect;
    ScreenTransitionEffectBody *result;

    object = allocate_flagged_object_node(0x12);
    if (object != NULL) {
        init_data.words[0] = 0x01000340;
        init_data.words[1] = 0x00200020;
        draw_textured_ellipse(&shared_effect_ellipse_parameters, &init_data.rect, 1, 0);

        part = object->position;
        object->update_callback = D_800243C4;
        part->x.w.i = source_part->x.w.i;
        part->y.w.i = source_part->y.w.i;
        part->z.w.i = source_part->z.w.i;

        effect = object->sprite;
        effect->source = screen_ellipse_effect_sprite_commands;
        effect->scale_y = 0xC00;
        effect->scale_x = 0xC00;
        /* the node body is the flash record this creator returns; the allocator hands back the bare node */
        ((ScreenTransitionEffectBody *)NODE_BODY(object))->owner = NODE_HEADER(caster);
    }

    result = NULL;
    if (object != NULL) {
        result = NODE_BODY(object);
    }
    return result;
}
