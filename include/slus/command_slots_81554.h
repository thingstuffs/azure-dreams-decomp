#ifndef SLUS_COMMAND_SLOTS_81554_H
#define SLUS_COMMAND_SLOTS_81554_H

#include "common.h"

/* UNION: append_message_text_pointer stores the address of a text through text, the other writers four script bytes through
 * word; the script reader gets the row as bytes and takes the four bytes after SCRIPT_OP_CALL as an address. */
typedef union MessageCommandWord {
    s32 word;
    const char *text;
    u8 bytes[4];
} MessageCommandWord;
extern MessageCommandWord script_message_command_words[32];

extern char script_message_default_record[1];
#endif
