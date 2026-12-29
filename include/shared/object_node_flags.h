#ifndef SHARED_OBJECT_NODE_FLAGS_H
#define SHARED_OBJECT_NODE_FLAGS_H

/* ObjectNodeHeader.flags (+0x1E), or the halfword at object body -2.
 * remove_marked_active_nodes unlinks nodes carrying this bit. */
#define NODE_REMOVE 0x8000 /* retirement request; remove_marked_active_nodes unlinks the node, then recycles it unless allocation flag 0x80 is set */
#define SETTINGS_SECONDARY_CHOICE 1 /* Brighten the second label when the alternate selector reads a set bit */
/* Brighten the enabled choice and clear party protection when the setting is saved */
#define SETTINGS_ALLOW_PARTY_ATTACK 2
#define SETTINGS_CLOSE_CHILDREN 0x8000 /* The children of the screen remove themselves */
/* Add velocity to all three position coordinates on each frame in node update mode 0. */
#define NODE_INTEGRATE_MOTION 0x8
#define NODE_KEEP_STORAGE 0x80 /* on removal the node is not put back on the free list */
#define NODE_EVICTABLE 0x200 /* may be removed when a new node finds no room */
#define NODE_SKIP_DRAW 0x800 /* the draw callback is not run */
/* 0x2000 has two meanings, on two kinds of node: tasks of scenes and menus, and actors on a dungeon floor. */
#define NODE_TASK_DONE 0x2000 /* scene and menu tasks: a linked task tells its parent that it finished */
#define NODE_EFFECT_STRUCK 0x2000 /* dungeon actor node: already hit by the running area effect */

/* The top bit of ObjectNodeHeader.update_callback. A routine's address has it, so a callback that was just stored runs
 * unless NODE_SKIP_CALLBACK is set. run_active_node_callbacks leaves out a node whose callback lacks it: new and
 * changed actors wait like that until they are ready. */
#define NODE_CALLBACK_RUNS 0x80000000

#endif
