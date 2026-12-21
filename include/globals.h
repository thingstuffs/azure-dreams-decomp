#ifndef GLOBALS_H
#define GLOBALS_H

/* Game globals accessed via $gp (small data). Each must be <= 8 bytes so the
 * compiler keeps it in small data and emits %gp_rel($gp) access, matching the
 * original -G8 build. Addresses are resolved by the linker from
 * config/generated/*.undefined_syms.txt. Names/types provisional. */

extern unsigned char display_spacing_byte_table[];

extern volatile int display_spacing_word_table[];
extern void *menu_count_template_table[];

extern int card_server_initialized[3];

extern struct S_80083178State saved_view_vectors;

#endif /* GLOBALS_H */
