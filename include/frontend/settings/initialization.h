#ifndef FRONTEND_SETTINGS_INITIALIZATION_H
#define FRONTEND_SETTINGS_INITIALIZATION_H
#include "common.h"
#include "shared/entity.h"
#include "frontend/settings.h"
/* The constructors copy a 0x28-byte panel or a 0x30-byte label containing a text pointer from these stack templates. */
typedef MainTitleValueEntry SettingsPanelTemplate;

typedef ColorEffect SettingsLabelTemplate;

/* The first two fixed-point coordinates in the settings construction frame. */
typedef struct SettingsPositionPair {
    Fixed1616 x;
    Fixed1616 y;
} SettingsPositionPair;

typedef struct SettingsInitializationFrame {
    SettingsPositionPair position;
    u8 pad_08[0x10];
    SettingsPanelTemplate panel;
    SettingsLabelTemplate label;
    u16 palette[0x100];
    RECT rectangle;
} SettingsInitializationFrame;

void func_80089c24(void);

#endif
