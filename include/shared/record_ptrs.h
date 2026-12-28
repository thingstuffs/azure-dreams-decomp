#ifndef SHARED_RECORD_PTRS_H
#define SHARED_RECORD_PTRS_H

/* Global pointers to records, declared once with their record types (include a record type's header to
 * dereference its pointer). Each is a single pointer, and only the pointer itself is accessed.
 * primary_actor_record and dungeon_player_actor point at one 0x12C-byte record, the dungeon player's
 * body (initialize_dungeon_player_and_camera sets primary_actor_record = node + 0x20 and dungeon_player_actor =
 * primary_actor_record), a PlayerRecord. Both are typed as its ActorRecord prefix (include/shared/entity.h)
 * because nearly every use is generic to actors. Player-only fields: ((PlayerRecord
 * *)primary_actor_record)->field. dungeon_player_actor is also the first element of the ring of actors:
 * a walk round all of them starts at it and ends when it comes to it again. */
struct ActorRecord;              /* include/shared/entity.h (include it to dereference) */
struct TownResourceContext;
extern struct ActorRecord *primary_actor_record;
extern struct ActorRecord *dungeon_player_actor;
/* The turn loop saves the next actor's node header before running its callback.
 * A dying or rescheduled actor can advance or replace that cursor. */
struct ObjectNodeHeader;
extern struct ObjectNodeHeader *actor_update_node_cursor;
extern struct TownResourceContext *town_scene_root;

#endif
