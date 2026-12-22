#include "shared/object_node.h"
#include "engine/graphics.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "dungeon/monster/beldo_large.h"
#include "dungeon/monster/beldo_large_overlay_object_data.h"
#include "engine/node.h"


/* Creates a sprite object with the selected sprite command and stores its global pointer. */
void create_encounter_overlay(s32 variant)
{
    ObjectNodeHeader *obj;
    EncounterOverlayBody *part;
    ObjectNodeHeader *call_obj;
    SpriteFrameState *sprite;
    SpritePartTexture *copy_src;
    ObjectPosition *coords;

    obj = allocate_flagged_object_node(0x12);
    if (obj != NULL) {
        call_obj = obj;
        part = NODE_BODY(obj);
        part->slide_timer = 0;
        part->variant = variant;
        (obj->update_callback) = D_8016F99C;
        register_node(call_obj, draw_linked_sprites);

        sprite = obj->sprite;
        sprite->flags &= (~(SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS));

        coords = obj->position;
        coords->x.w.i = 0xA0;
        coords->y.w.i = 0xA;
        coords->z.w.i = 2;

        sprite = obj->sprite;
        sprite->scale_y = 0x1000;
        sprite->scale_x = 0x1000;
        sprite->color.c.b = 0x80;
        sprite->color.c.g = 0x80;
        sprite->color.c.r = 0x80;

        if (variant == 0) {

            copy_src = &encounter_overlay_part_command;
            part->command = *copy_src;
            encounter_object_slots[0] = obj;
        } else {

            copy_src = &beldo_overlay_texture_command;
            part->command = *copy_src;
            encounter_object_slots[1] = obj;
        }
        sprite->source = &part->command;
    }
}
