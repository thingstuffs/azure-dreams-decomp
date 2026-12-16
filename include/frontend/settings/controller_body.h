#ifndef FRONTEND_SETTINGS_CONTROLLER_BODY_H
#define FRONTEND_SETTINGS_CONTROLLER_BODY_H
#include "common.h"
#include "shared/object_node.h"
#include "shared/transition_slots.h"
struct SettingsControllerBody;
/* The sliding sprites and the two selection markers share the controller
 * link and state. The controller keeps their headers in both slot arrays. */
typedef struct SettingsEffectObjectBody {
    /* 0x00 */ struct SettingsControllerBody *owner;
    /* 0x04 */ u8 pad_04[4];
    /* 0x08 */ s16 state;
    /* 0x0A */ u16 ticks;
    /* 0x0C */ s16 index;
} SettingsEffectObjectBody;

typedef struct SettingsControllerChildNode {
    ObjectNodeHeader header;
    SettingsEffectObjectBody body;
} SettingsControllerChildNode;

/* Created and dispatched by create_settings_controller. */
typedef struct SettingsControllerBody {
    unsigned char pad_00[4];
    SettingsControllerChildNode *slotsA[3];
    SettingsControllerChildNode *slotsB[2];
    TransitionSlot fade;
    short state;
    unsigned short counter;
    short selected_item;
    unsigned short flags;
} SettingsMenuBody;
#endif
