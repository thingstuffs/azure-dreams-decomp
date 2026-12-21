#include "common.h"
#include "shared/object_node.h"
#include "town/scene.h"
#include "town/paired_indicators.h"
#include "town/scene/object.h"
#include "town/data.h"
#define AZ_FOREIGN_LOCAL_FUNC_8023FA58
#include "town/devkit/old_minigame_imports.h"
#undef AZ_FOREIGN_LOCAL_FUNC_8023FA58


extern void func_8023FA58(); /* Unprototyped: this site's argument count or types differ from the foreign program's import prototype */

extern u8 D_80526704[];

extern u8 D_80530154[];

/* Build the town HUD: the frame object, its three child slots, the gauge sprite and the five icons. */
void create_town_hud(void) {
    ObjectNodeHeader *object;
    ObjectNodeHeader *controller;
    SlotMachineBody *parent;
    s8 *slot;
    SlotGaugeBody *gauge;
    SlotReelBody *reel;
    ObjectPosition *position;
    s32 i;
    s32 case_value;
    RECT rect;
    u8 *common_value;
    u8 *child_handler;

    parent = NULL;
    object = func_800373DC(0x32);
    common_value = D_80526704;
    if (object != NULL) {
        controller = object;
        parent = NODE_BODY(controller);
        position = object->position;
        controller->update_callback = update_slot_machine;
        position->x.v = 0x04600000;
        position->y.v = 0x03600000;
        parent->mode_data = common_value;
        func_8023FA58(parent, position, D_80530154, position);
    }

    child_handler = D_8052D4B8;
    slot = (s8 *)parent + 8;
    i = 2;
    do {
        object = func_800373DC(2);
        /* BUG: The allocation above is not checked. With the node pool exhausted, retail stores through the null parent pointer
         * here; the low 64 KB is mapped on the console, so the store does not fault. */
        *(ObjectNodeHeader **)(slot + 0x4C) = object;
        if (object != NULL) {
            object->update_callback = child_handler;
            reel = NODE_BODY(object);
            reel->index = i;
            reel->machine = parent;
        }
        i--;
        slot -= 4;
    } while (i >= 0);

    object = func_800373DC(0x136);
    i = 4;
    if (object != NULL) {
        /* Codegen-matching initializer (owner trade 10-12, cleanup candidate): at 2.6.3 only a NON-constant
         * initializer emits the CLOBBER that makes rgb a global allocno; the value is overwritten below. */
        /* UNION: The initialized rgb local receives the color copied to the new display state. */
        union { s32 v; } rgb = { i };

        func_8003BC18(object, town_hud_object_template);
        position = object->position;
        {
            /* UNION: The state initializer takes the new object's sprite pointer for the stores below. */
            union { s8 *v; } state = { (s8 *)object->sprite };
            LitMeshSprite *mesh = (LitMeshSprite *)state.v;

            object->update_callback = D_8052DE94;
            gauge = NODE_BODY(object);
            gauge->machine = parent;
            mesh->scale[0] = 0x1000;
            mesh->scale[1] = 0x1000;
            mesh->scale[2] = 0x1000;
            mesh->mesh_index = 0x2B;
            mesh->clut = 0;
            mesh->flags = 0;
            mesh->tpage_abr = 0;
            mesh->rotation[0] = 0;
            mesh->rotation[1] = 0;
            mesh->rotation[2] = 0;
            mesh->frame_entry = 0;
            mesh->frame_index = 0;
            mesh->frame_ticks = 0;
            rgb.v = 0x00808080;
            mesh->color.word = rgb.v;
            position->x.v = 0x04400000;
            position->y.v = 0x02C00000;
            position->z.v = 0;
            gauge->mode_data = common_value;
            func_8023FA58(gauge->mode_record,
                          object->position, D_80530184, position);
        }
    }

    do {
        object = func_800373DC(0x100);
        if (object != NULL) {
            func_8003BC18(object, D_8052E1E0);
            ((PairedIndicators *)(object + 1))->owner = (IndicatorOwner *)parent;
            object->update_callback = D_8052DF68;
            ((PairedIndicators *)(object + 1))->kind = (s16)i;
            object = NODE_BODY(object);
            switch (i) {
            case 0:
                case_value = 1;
                ((PairedIndicators *)object)->threshold = (s16)case_value;
                break;
            case 1:
            case 2:
                case_value = 2;
                ((PairedIndicators *)object)->threshold = (s16)case_value;
                break;
            case 3:
            case 4:
                case_value = 3;
                ((PairedIndicators *)object)->threshold = (s16)case_value;
                break;
            default:
                break;
            }
            i--;
        } else {
            i--;
        }
    } while (i >= 0);
    rect.x = 0x40;
    rect.y = 0x1D0;
    rect.w = 0x20;
    rect.h = 1;
    func_8006E8B8(&rect, town_hud_two_phase_strip_backup);
    rect.x = 0xC0;
    rect.y = 0x1F8;
    rect.w = 0x30;
    rect.h = 1;
    func_8006E8B8(&rect, town_hud_image_data);
}
