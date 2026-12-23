#ifndef SHARED_ACTION_HANDLER_TABLES_DATA_H
#define SHARED_ACTION_HANDLER_TABLES_DATA_H

#include "common.h"

/* Two pointers each, to rows of eight direction frames; the next named objects begin eight bytes after. */
extern u8 *action_object_direction_frames[2];
extern u8 *movement_interaction_direction_frames[2];
extern u8 *throw_direction_frames[2];

/* Scene dispatch selects a word by the record index. The placed tables have
 * separate bindings, so this declaration leaves their extents open. */
extern u8 *standing_direction_frames[];

#endif
