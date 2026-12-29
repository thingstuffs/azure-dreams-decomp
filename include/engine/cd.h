#ifndef ENGINE_CD_H
#define ENGINE_CD_H
/* CD queue and resource loading, including the item view completion callback. */

#include "common.h"

struct SpriteBundle;
struct CdQueueEntry;

struct ObjectNodeHeader;

/* cd_command_queue.c */
int cd_poll_and_get_sector(void);

void drain_cd_command_queue(void);

/* item_view_read.c */
void finish_cd_load_and_create_item_view(struct ObjectNodeHeader *owner);

/* cd_command_queue.c */
struct CdQueueEntry *enqueue_cd_command_record(s16 entry_type, void *entry_value, void *payload);

s32 get_cd_command_queue_depth(void);

/* load_cd_resource.c */
struct SpriteBundle **load_cd_resource(int resource_id);

/* Data declarations. */
#include "engine/scene/command_words.h"
extern struct SpriteBundle *loaded_cd_resource_handle;

#endif
