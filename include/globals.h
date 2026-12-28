#ifndef GLOBALS_H
#define GLOBALS_H

/* Display tables, and the flag that says the card server is set up. Names and types are provisional. */

extern unsigned char display_spacing_byte_table[];

extern void *volatile menu_opening_icon_commands[];
extern void *menu_count_template_table[];

extern int card_server_initialized;

#endif /* GLOBALS_H */
