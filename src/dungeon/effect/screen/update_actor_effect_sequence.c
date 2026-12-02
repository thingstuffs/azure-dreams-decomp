#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/dungeon_moving_views.h"

#ifndef NULL
#define NULL 0
#endif

typedef struct S_80024578_0 {
    u8 pad_00[0x8];
    void * unk_08;
    void * unk_0C;
    void * unk_10;
    u8 pad_14[0x14];
    s32 unk_28;
} S_80024578_0;   /* object in create_screen_ellipse_effect */

   /* part in create_screen_ellipse_effect */

   /* arg0 in create_screen_ellipse_effect */

#include "dungeon/effect/screen.h"
extern struct DungeonParameters shared_effect_ellipse_parameters;

/* Allocate and initialize an effect object from the supplied part data. */
void *create_screen_ellipse_effect(ObjectPosition *source_part, s32 offset_base) {
    GpuRectBuffer init_data;
    ObjectNodeHeader *object;
    ObjectPosition *part;
    SpriteFrameState *effect;
    void *result;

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
        ((S_80024578_0 *)object)->unk_28 = offset_base - 0x20;
    }

    result = NULL;
    if (object != NULL) {
        result = NODE_BODY(object);
    }
    return result;
}
