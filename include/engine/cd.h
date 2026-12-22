#ifndef ENGINE_CD_H
#define ENGINE_CD_H
/* Prototypes of the functions defined in src/engine/cd/. */

#include "common.h"

struct SpriteBundle;

struct ObjectNodeHeader;
struct SlusCdQueueEntry;

/* cd_poll_and_get_sector.c */
int cd_poll_and_get_sector(void);

/* drain_cd_command_queue.c */
void drain_cd_command_queue(void);
void func_8003F320(void);

/* drain_cd_command_queue_second.c */
void finish_cd_load_and_initialize_target(struct ObjectNodeHeader *owner);

/* enqueue_cd_command_record.c */
struct SlusCdQueueEntry *enqueue_cd_command_record(s16 entry_type, s32 entry_value, void *payload);

/* get_cd_command_queue_depth.c */
s32 get_cd_command_queue_depth(void);

/* load_cd_resource.c */
struct SpriteBundle **load_cd_resource(int resource_id);

/* Data declarations. */
#include "engine/scene/command_words.h"
extern struct SpriteBundle *loaded_cd_resource_handle;

#endif
