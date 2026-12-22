/* The same code as func_808B98AC, linked at another address. */
#include "common.h"
#include "town/devkit.h"
/* Replaces devkit_packed_index_b with its previous value times eight plus devkit_packed_index_b_offset. */
void shift_index_and_add_offset_b(void) { u32 *index = &devkit_packed_index_b; *index = (*index << 3) + devkit_packed_index_b_offset; }
