#ifndef SHARED_RECORD_PTRS_H
#define SHARED_RECORD_PTRS_H

/* Each global is a single pointer declared here with its record type. Include the record's header to access its
 * fields.
 *
 * spawn_dungeon_player_and_init_camera publishes the same node body in two slots.
 * dungeon_player_actor names the whole player. Its first member is the actor
 * at the head of the turn ring. Use &dungeon_player_actor->actor for actor calls.
 * primary_actor_record names that first member. ItemTargetMarkerBody.target
 * holds &primary_actor_record or the address of a familiar slot, both ActorRecord **.
 * Recover the enclosing PlayerRecord from primary_actor_record only for player fields.
 * A pooled actor with NODE_WITH_ANIMATION has its position at +0xBC. */
struct PlayerRecord;
struct ActorRecord;
struct TownResourceContext;
extern struct ActorRecord *primary_actor_record;
extern struct PlayerRecord *dungeon_player_actor;
/* The turn loop saves the next actor's node header before running its callback.
 * A dying or rescheduled actor can advance or replace that cursor. */
struct ObjectNodeHeader;
extern struct ObjectNodeHeader *actor_update_node_cursor;
extern struct TownResourceContext *town_scene_root;

#endif
