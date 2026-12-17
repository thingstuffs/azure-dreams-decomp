#include "common.h"
#include "town/scene/object/menu_label_data.h"
#include "town/scene/collection.h"
#include "town/scene/animation.h"
#include "town/scene/object.h"
#include "town/scene/object/menu_visual_data.h"
#define AZ_FOREIGN_LOCAL_FUNC_80050BFC
#include "town/devkit/old_minigame_imports.h"
#undef AZ_FOREIGN_LOCAL_FUNC_80050BFC

extern void func_80050BFC(s32, void *); /* Unprototyped: this site's argument count or types differ from the foreign program's import prototype */

/* Build the title-screen menu: the cursor object plus the two rows of three entries, linked to the shared anchor. */
s32 create_title_menu_cursor(void)
{
    FallingSceneController *anchor = 0;
    FallingSceneLabelTexts header_texts = falling_scene_header_label_texts;
    FallingSceneLabelTexts counter_texts = falling_scene_counter_label_texts;
    ObjectNodeHeader *object;
    FallingSceneLabel *label;
    FallingScenePanel *panel;
    s32 shared_part_y;
    s32 i;
    s32 y_second;

    func_80050BFC(0x552, &falling_scene_counter_label_texts);
    func_8003F8A8(7);
    func_800351A8(0x3E, 0);

    object = func_800374FC(0x136, &scene_object_factory_data);
    i = 2;
    if (object != 0) {
        anchor = NODE_BODY(object);
        object->update_callback = D_8052B5A4;
        anchor->count = 0x1E;
        anchor->phase = func_80071494() & 3;
        anchor->flags |= 4;
    }

    shared_part_y = 0xD0;
    do {
        object = func_800374FC(1, &scene_object_factory_data);
        if (object != 0) {
            label = NODE_BODY(object);
            object->update_callback = D_8052BAAC;
            func_8003BC18(object, menu_entry_draw_callback_address);
            label->y = 0xB4;
            label->blend_mode = 3;
            label->clut = 0x7C80;
            label->x = shared_part_y;
            label->color = 0x00808080;
            label->text = header_texts.text[i];
            label->owner = anchor;
        }
        i--;
        shared_part_y -= 0x58;
    } while (i >= 0);

    i = 2;
    y_second = 0xD8;
    do {
        object = func_800374FC(1, &scene_object_factory_data);
        if (object != 0) {
            label = NODE_BODY(object);
            object->update_callback = D_8052BB00;
            func_8003BC18(object, menu_entry_draw_callback_address);
            label->y = 0xC4;
            label->blend_mode = 3;
            label->clut = 0x7C80;
            label->x = y_second;
            label->color = 0x00808080;
            label->text = counter_texts.text[i];

            switch (i) {
            case 0:
                label->value_source = &anchor->value;
                break;
            case 2:
                label->value_source = &anchor->count;
                break;
            case 1:
                label->value_source = &anchor->level;
                break;
            }
            label->owner = anchor;
        }
        i--;
        y_second -= 0x58;
    } while (i >= 0);

    i = 2;
    shared_part_y = 0xCC;
    do {
        object = func_800374FC(1, &scene_object_factory_data);
        i--;
        if (object != 0) {
            panel = NODE_BODY(object);
            object->update_callback = D_8052BB98;
            func_8003BC18(object, menu_cursor_object_template);
            panel->y = 0xB0;
            panel->width = 0x50;
            panel->height = 0x20;
            panel->x = shared_part_y;
            panel->mode = 2;
            panel->color = 0x00404040;
            panel->owner = anchor;
            panel->flags |= 1;
        }
        shared_part_y -= 0x58;
    } while (i >= 0);

    return 0;
}

/* MECHANISM: Declare the held s3 anchor before two independent 12-byte stack locals to match the 0x48 prologue.
   The three-way selection is a switch: gcc 2.7.2 emits the balanced tree (beq ==1, slti 2, beq ==0,
   beq ==2) retail shows, case 1 last so its addiu falls into the join; each case stores its own
   anchor offset and the join stores the anchor (the old default arm's jump is now the missing-default fall-out).
   The switch's end label also ends the fall-through extended block, so shared_part_y stays
   s2+0xC instead of CSE-folding to s0+0x2C - no keep needed. */
