#ifndef MAIN_TITLE_CALLBACKS_H
#define MAIN_TITLE_CALLBACKS_H
#include "common.h"
#include "frontend/settings.h"

struct Menu;
struct MainTitleValueEntry;
struct MainValue;
struct ColorEffect;
struct ObjectPosition;
#include "frontend/libcard.h"
void func_80089A14(unsigned short *data);
void set_output(struct MainValue **value_slot, u8 *output, struct MainValue *value);
void cycle_owner_effect_color(struct ColorEffect *effect);
#endif
