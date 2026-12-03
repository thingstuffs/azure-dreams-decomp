#ifndef SLUS_MESSAGE_MODE_81550_H
#define SLUS_MESSAGE_MODE_81550_H

#include "common.h"

typedef void (*MessageModeHandler)(char *buffer);

extern s32 message_handler_mode;
extern MessageModeHandler message_mode_handlers[];
extern char *strrchr(const char *str, s32 ch);

extern char message_mode_work_buffer[2];
extern char message_conversion_buffer[0x100];
extern u32 message_embedded_control_words[0x24];

#endif
