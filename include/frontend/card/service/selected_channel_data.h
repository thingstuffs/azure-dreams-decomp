#ifndef FRONTEND_CARD_SERVICE_SELECTED_CHANNEL_DATA_H
#define FRONTEND_CARD_SERVICE_SELECTED_CHANNEL_DATA_H

#include "common.h"

enum DevCardChannel {
    DEV_CARD_PORT_ONE = 0,
    DEV_CARD_PORT_TWO = 16
};

/* Requests take the channel code. A nonzero code selects array index 1. */
extern s32 card_selected_channel;

#endif
