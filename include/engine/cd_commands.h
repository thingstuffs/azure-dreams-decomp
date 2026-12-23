#ifndef ENGINE_CD_COMMANDS_H
#define ENGINE_CD_COMMANDS_H

#include "sdk/libcd_commands.h"

/* Control_CD and its queue take a drive command or one of their own codes: this one calls the given routine when the queue
 * reaches the entry; 0, 0xFC and 0xFE are private codes too. In cd_command_phase 0xFF means idle. */
#define CD_QUEUE_CALLBACK 0xFF

#endif
