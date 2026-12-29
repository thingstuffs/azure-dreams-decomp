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
    EncounterOverlayBody *overlay;
    SpriteFrameState *sprite;
    SpritePartTexture *copy_src;
    ObjectPosition *coords;

    obj = allocate_flagged_object_node(NODE_WITH_SPRITE);
    if (obj != NULL) {
        overlay = NODE_BODY(obj);
        overlay->slide_timer = 0;
        overlay->variant = variant;
        obj->update_callback = animate_encounter_overlay_slide;
        register_node(obj, draw_linked_sprites);

        sprite = obj->sprite;
        sprite->flags &= (~(SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS));

        coords = obj->position;
        coords->x.w.i = 0xA0;
        coords->y.w.i = 0xA;
        coords->z.w.i = 2;

        sprite = obj->sprite;
        sprite->scale_x = sprite->scale_y = ONE;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;

        if (variant == BELDO_OVERLAY_PRIMARY) {

            copy_src = &encounter_overlay_part_command;
            overlay->command = *copy_src;
            encounter_object_slots[BELDO_OVERLAY_PRIMARY] = obj;
        } else {

            copy_src = &beldo_overlay_texture_command;
            overlay->command = *copy_src;
            encounter_object_slots[BELDO_OVERLAY_SECONDARY] = obj;
        }
        sprite->source = &overlay->command;
    }
}
