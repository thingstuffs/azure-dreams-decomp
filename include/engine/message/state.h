#ifndef ENGINE_MESSAGE_STATE_H
#define ENGINE_MESSAGE_STATE_H
/* Prototypes of the functions defined in src/engine/message/state/. */

#include "common.h"

struct MessageWindow;

/* wait_for_message_flag.c */
void wait_for_message_flag(struct MessageWindow *window);

/* start_single_column_choice_wait.c */
void start_single_column_choice_wait(struct MessageWindow *window);

/* start_two_column_choice_wait.c */
void start_two_column_choice_wait(struct MessageWindow *window);

/* start_timed_choice_wait.c */
void start_timed_choice_wait(struct MessageWindow *window);

#endif
