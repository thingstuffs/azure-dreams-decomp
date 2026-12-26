#ifndef SLUS_MESSAGE_MODE_81550_H
#define SLUS_MESSAGE_MODE_81550_H

#include "common.h"

typedef void (*MessageModeHandler)(u8 *script);

extern MessageModeHandler message_mode_handlers[];
extern char *strrchr(const char *str, s32 ch);

#include "slus/data.h"
extern u8 message_conversion_buffer[0x100]; /* a script: control bytes around the converted text */
extern u32 message_embedded_control_words[0x24];

#endif
