#ifndef MAIN_TITLE_CALLBACKS_H
#define MAIN_TITLE_CALLBACKS_H
#include "common.h"
#include "frontend/settings.h"

struct Menu;
struct MainTitleValueEntry;
struct SettingsOwnerLinkedBody;
struct ColorEffect;
struct ObjectPosition;
#include "frontend/libcard.h"
void set_output(struct SettingsOwnerLinkedBody *body, struct ObjectPosition *output, struct SpriteFrameState *sprite);
void cycle_owner_effect_color(struct ColorEffect *effect);
#endif
