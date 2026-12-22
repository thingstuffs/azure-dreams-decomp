#include "common.h"
#include "town/devkit.h"
/* Replaces devkit_packed_index_c with its previous value times eight plus devkit_packed_index_c_offset. */
void shift_index_and_add_offset_c(void) { u32 *index = &devkit_packed_index_c; *index = (*index << 3) + devkit_packed_index_c_offset; }
