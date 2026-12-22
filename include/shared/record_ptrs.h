#ifndef SHARED_RECORD_PTRS_H
#define SHARED_RECORD_PTRS_H

/* Global pointers to records, declared once with their record types (include a record type's header to
 * dereference its pointer). Each is a single pointer, and only the pointer itself is accessed.
 * primary_actor_record and dungeon_actor_ring_anchor point at one 0x12C-byte record, the dungeon player's
 * body (initialize_dungeon_actor sets primary_actor_record = node + 0x20 and dungeon_actor_ring_anchor =
 * primary_actor_record), a PlayerRecord. Both are typed as its ActorRecord prefix (include/shared/entity.h)
 * because nearly every use is generic to actors. Player-only fields: ((PlayerRecord
 * *)primary_actor_record)->field. */
struct ActorRecord;              /* include/shared/entity.h (include it to dereference) */
struct TownResourceContext;
extern struct ActorRecord *primary_actor_record;
extern struct ActorRecord *dungeon_actor_ring_anchor;
/* The turn loop saves the next actor's node header before running its callback.
 * A dying or rescheduled actor can advance or replace that cursor. */
struct ObjectNodeHeader;
extern struct ObjectNodeHeader *actor_update_node_cursor;
extern struct TownResourceContext *town_scene_root;

#endif
