#include "common.h"
#include "shared/object_node.h"
#include "town/scene.h"
#include "town/paired_indicators.h"
#include "town/scene/object.h"
#include "town/data.h"
#include "town/scene/dialogue.h"
#include "town/devkit/old_minigame_imports.h"
#include "town/minigame.h"

/* The indicator pair in an object node's body. */
static inline PairedIndicators *paired_indicators(ObjectNodeHeader *node) {
    return NODE_BODY(node);
}

/* Starts the older slot machine: the machine, its three reels, the mesh that is probably the lever and the five pay lines. */
void old_slots_initialize(void) {
    ObjectNodeHeader *object;
    ObjectNodeHeader *controller;
    SlotMachineBody *parent;
    SlotGaugeBody *lever;
    SlotReelBody *reel;
    ObjectPosition *position;
    PairedIndicators *indicator;
    LitMeshSprite *mesh;
    s32 i;
    RECT rect;
    const u8 *interaction_script;
    void (*child_handler)();

    parent = NULL;
    object = old_minigame_allocate_flagged_object_node(NODE_WITH_SPRITE | 0x20);
    interaction_script = devkit_slot_machine_empty_interaction_script;
    if (object != NULL) {
        controller = object;
        parent = NODE_BODY(controller);
        position = object->position;
        controller->update_callback = old_slots_update_machine;
        position->x.v = WORLD_UNITS(1120);
        position->y.v = WORLD_UNITS(864);
        parent->interaction_script = interaction_script;
        old_minigame_init_scene_collider(&parent->scene, position, &devkit_slot_machine_trigger_bounds);
    }

    child_handler = old_slots_update_reel_scroll;
    i = SLOT_REEL_RIGHT;
    do {
        object = old_minigame_allocate_flagged_object_node(NODE_SPRITE);
        /* BUG: Nothing here asks whether the parent was allocated. With the node pool exhausted, retail stores
         * through the null parent pointer here; the low 64 KB is mapped on the console, so the store does not fault. */
        parent->reels[i] = (SlotReelNode *)object;
        if (object != NULL) {
            object->update_callback = child_handler;
            reel = NODE_BODY(object);
            reel->index = i;
            reel->machine = parent;
        }
        i--;
    } while (i >= SLOT_REEL_LEFT);

    object = old_minigame_allocate_flagged_object_node(NODE_WITH_ANIMATION | NODE_TOWN_OBJECT);
    if (object != NULL) {
        old_minigame_register_node(object, old_minigame_draw_linked_lit_meshes);
        position = object->position;
        mesh = (LitMeshSprite *)object->sprite;
        object->update_callback = old_slots_update_start_lever;
        lever = NODE_BODY(object);
        lever->machine = parent;
        mesh->clut = 0;
        mesh->flags = 0;
        mesh->tpage_abr = 0;
        mesh->rotation[0] = 0;
        mesh->rotation[1] = 0;
        mesh->rotation[2] = 0;
        mesh->frame_entry = NULL;
        mesh->frame_index = 0;
        mesh->frame_ticks = 0;
        mesh->scale[0] = ONE;
        mesh->scale[1] = ONE;
        mesh->scale[2] = ONE;
        mesh->mesh_index = 0x2B;
        mesh->color.word = COLOR_NEUTRAL;
        position->x.v = WORLD_UNITS(1088);
        position->y.v = WORLD_UNITS(704);
        position->z.v = 0;
        lever->interaction_script = interaction_script;
        old_minigame_init_scene_collider(&lever->scene, object->position, town_hud_gauge_collision_bounds);
    }

    for (i = PAY_LINE_SECOND_HIGH; i >= 0; i--) {
        object = old_minigame_allocate_flagged_object_node(NODE_ANIMATION);
        if (object != NULL) {
            indicator = NODE_BODY(object);
            old_minigame_register_node(object, old_slots_draw_pay_lines);
            indicator->owner = parent;
            object->update_callback = old_slots_update_pay_line;
            indicator->pay_line = i;
            switch (i) {
            case PAY_LINE_MIDDLE:
                indicator->minimum_bet = SLOTS_MIN_BET;
                break;
            case PAY_LINE_UPPER:
            case PAY_LINE_LOWER:
                indicator->minimum_bet = SLOTS_OUTER_BET;
                break;
            case PAY_LINE_FIRST_HIGH:
            case PAY_LINE_SECOND_HIGH:
                indicator->minimum_bet = SLOTS_MAX_BET;
                break;
            }
        }
    }
    rect.x = 64;
    rect.y = 464;
    rect.w = JACKPOT_PAIR_COLORS;
    rect.h = 1;
    old_minigame_StoreImage(&rect, old_slots_two_phase_strip_backup);
    rect.x = 192;
    rect.y = 504;
    rect.w = JACKPOT_TRIO_COLORS;
    rect.h = 1;
    old_minigame_StoreImage(&rect, old_slots_three_phase_strip_backup);
}
