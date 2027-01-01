#ifndef FRONTEND_CARD_SERVICE_OPERATION_STATE_DATA_H
#define FRONTEND_CARD_SERVICE_OPERATION_STATE_DATA_H

#include "common.h"

extern s32 card_ui_operation_state;
enum DevCardLoadCache {
    DEV_CARD_LOAD_NEEDED = 0,
    DEV_CARD_LOAD_DONE = 1
};
extern s32 dev_card_channel_completion_flags[2];

#endif
