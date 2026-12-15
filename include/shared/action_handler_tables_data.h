#ifndef SHARED_ACTION_HANDLER_TABLES_DATA_H
#define SHARED_ACTION_HANDLER_TABLES_DATA_H

#include "common.h"

/* The next named objects begin eight bytes after each table. */
extern u8 *action_object_handler_table[2];
extern u8 *movement_action_handler_table[2];
extern u8 *countdown_action_handler_table[2];

/* Scene dispatch selects a word by the record index. The placed tables have
 * separate bindings, so this declaration leaves their extents open. */
extern u8 *town_scene_record_handlers[];

#endif
