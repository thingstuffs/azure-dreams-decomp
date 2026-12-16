#ifndef ENGINE_MENU_STATE_CALLBACK_DATA_H
#define ENGINE_MENU_STATE_CALLBACK_DATA_H

#include "common.h"

typedef s32 (*MenuStateCallback)(void *parent, s32 argument);
extern MenuStateCallback menu_state_callbacks[];

#endif
