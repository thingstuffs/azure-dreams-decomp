#ifndef SHARED_SYS_FLAGS_H
#define SHARED_SYS_FLAGS_H

/* system_update_flags: the session flag word, also reached as GAME_STATE->log.head.flags; the bits are enum
 * ActionLogFlags (shared/action_log_codes.h). While LOG_RESTORE is set, as in replay_actor_status_slots, evictable
 * nodes are not allocated. Used by every program except ovmovie. move_player_forward needs it under this name of its
 * own. */
extern unsigned short system_update_flags;

#endif
