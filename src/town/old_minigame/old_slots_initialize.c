#include "common.h"
#include "shared/object_node.h"
#include "town/scene.h"
#include "town/paired_indicators.h"
#include "town/scene/object.h"
#include "town/data.h"
#include "town/scene/dialogue.h"
#define AZ_FOREIGN_LOCAL_FUNC_8023FA58
#include "town/devkit/old_minigame_imports.h"
#undef AZ_FOREIGN_LOCAL_FUNC_8023FA58


extern void func_8023FA58(); /* Unprototyped: this site's argument count or types differ from the foreign program's import prototype */



/* The indicator pair in an object node's body. */
static inline PairedIndicators *paired_indicators(ObjectNodeHeader *node) {
    return NODE_BODY(node);
}

/* Starts the older slot machine: the machine, its three reels, the mesh that is probably the lever and the five pay lines. */
void old_slots_initialize(void) {
    ObjectNodeHeader *object;
    ObjectNodeHeader *controller;
    SlotMachineBody *parent;
    SlotGaugeBody *gauge;
    SlotReelBody *reel;
    ObjectPosition *position;
    PairedIndicators *indicator;
    s32 i;
    RECT rect;
    const u8 *interaction_script;
    void (*child_handler)();

    parent = NULL;
    object = allocate_flagged_object_node_800373DC(NODE_WITH_SPRITE | 0x20);
    interaction_script = devkit_slot_machine_empty_interaction_script;
    if (object != NULL) {
        controller = object;
        parent = NODE_BODY(controller);
        position = object->position;
        controller->update_callback = old_slots_update_machine;
        position->x.v = WORLD_UNITS(0x460);
        position->y.v = WORLD_UNITS(0x360);
        parent->interaction_script = interaction_script;
        func_8023FA58(parent, position, devkit_slot_machine_trigger_bounds);
    }

    child_handler = old_slots_update_reel_scroll;
    i = 2;
    do {
        object = allocate_flagged_object_node_800373DC(NODE_SPRITE);
        /* BUG: The allocation above is not checked. With the node pool exhausted, retail stores through the null parent pointer
         * here; the low 64 KB is mapped on the console, so the store does not fault. */
        parent->reels[i] = (SlotReelNode *)object;
        if (object != NULL) {
            object->update_callback = child_handler;
            reel = NODE_BODY(object);
            reel->index = i;
            reel->machine = parent;
        }
        i--;
    } while (i >= 0);

    object = allocate_flagged_object_node_800373DC(NODE_WITH_ANIMATION | NODE_TOWN_OBJECT);
    if (object != NULL) {
        /* rgb is initialized from i only to match the original; the value is overwritten below. */
        /* UNION: The initialized rgb local receives the color copied to the new display state. */
        union { s32 v; } rgb = { i };

        register_node_8003BC18(object, draw_linked_lit_meshes_8003D588);
        position = object->position;
        {
            /* UNION: The state initializer takes the new object's sprite pointer for the stores below. */
            union { LitMeshSprite *v; } state = { (LitMeshSprite *)object->sprite };
            LitMeshSprite *mesh = state.v;

            object->update_callback = old_slots_update_start_lever;
            gauge = NODE_BODY(object);
            gauge->machine = parent;
            mesh->scale[0] = ONE;
            mesh->scale[1] = ONE;
            mesh->scale[2] = ONE;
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
            rgb.v = COLOR_NEUTRAL;
            mesh->color.word = rgb.v;
            position->x.v = WORLD_UNITS(0x440);
            position->y.v = WORLD_UNITS(0x2C0);
            position->z.v = 0;
            gauge->interaction_script = interaction_script;
            func_8023FA58(gauge->mode_record, object->position, town_hud_gauge_collision_bounds, position);
        }
    }

    for (i = 4; i >= 0; i--) {
        object = allocate_flagged_object_node_800373DC(NODE_ANIMATION);
        if (object != NULL) {
            indicator = NODE_BODY(object);
            register_node_8003BC18(object, old_slots_draw_pay_lines);
            indicator->owner = parent;
            object->update_callback = old_slots_update_pay_line;
            indicator->kind = i;
            switch (i) {
            case 0:
                indicator->threshold = 1;
                break;
            case 1:
            case 2:
                indicator->threshold = 2;
                break;
            case 3:
            case 4:
                indicator->threshold = 3;
                break;
            }
        }
    }
    rect.x = 0x40;
    rect.y = 0x1D0;
    rect.w = 0x20;
    rect.h = 1;
    StoreImage_8006E8B8(&rect, town_hud_two_phase_strip_backup);
    rect.x = 0xC0;
    rect.y = 0x1F8;
    rect.w = 0x30;
    rect.h = 1;
    StoreImage_8006E8B8(&rect, town_hud_image_data);
}
