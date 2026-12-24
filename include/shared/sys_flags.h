#ifndef SHARED_SYS_FLAGS_H
#define SHARED_SYS_FLAGS_H

/* system_update_flags: a system-wide u16 flag word, used by every program except ovmovie. Bits seen: 0x2 (set
 * around callback replays in replay_actor_status_slots; allocate_flagged_object_node and allocate_list_node
 * test it with their 0x200 flag), 0x8 and 0x10 (dungeon tests), 0x1 (dungeon menus); they are cleared as &
 * 0xFFF6 and & 0xFFF8. The meaning of each bit is not known. The word is
 * also GAME_STATE->log.head.flags; try_move_player keeps its registers only with a name of its own for it. */
extern unsigned short system_update_flags;

#endif
