#ifndef ENGINE_MESSAGE_STATE_H
#define ENGINE_MESSAGE_STATE_H
/* Prototypes of the functions defined in src/engine/message/state/ (one true prototype each; maintained by tools/headers). */

#include "common.h"

struct MessageWindow;

/* wait_for_message_flag.c */
void wait_for_message_flag(struct MessageWindow *window);

/* wait_for_message_confirm_flag.c */
void wait_for_message_confirm_flag(struct MessageWindow *window);

/* wait_for_message_ready_flag.c */
void wait_for_message_ready_flag(struct MessageWindow *window);

/* wait_for_message_input_flag.c */
void wait_for_message_input_flag(struct MessageWindow *window);

#endif
