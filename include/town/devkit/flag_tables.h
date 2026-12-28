#ifndef TOWN_DEVKIT_FLAG_TABLES_H
#define TOWN_DEVKIT_FLAG_TABLES_H

/* The rows of the flag tables in the development town images. */

#include "common.h"

/* One step: the flag that marks it as done, and the list of flags that must be set before. */
typedef struct DevkitStepFlag {
    u16 flag_id;
    u16 flag_list_index; /* selects an entry of row_requirement_flag_lists */
} DevkitStepFlag;

/* A pair of flag indices. propagate_indexed_flag_pair copies the source flag into the target flag and sets the source flag
 * after that, so the target says that the source was already set before. */
typedef struct DevkitFlagPair {
    u16 source;
    u16 target;
} DevkitFlagPair;

#endif
