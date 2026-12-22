#ifndef GLOBALS_H
#define GLOBALS_H

/* Game globals of at most 8 bytes each. They must stay that small to match the original. Their addresses come
 * from the link step. Names and types are provisional. */

extern unsigned char display_spacing_byte_table[];

extern void *volatile display_spacing_word_table[];
extern void *menu_count_template_table[];

extern int card_server_initialized;

#endif /* GLOBALS_H */
