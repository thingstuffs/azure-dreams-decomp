#ifndef DUNGEON_EFFECT_LINKED_POINT_PACKET_H
#define DUNGEON_EFFECT_LINKED_POINT_PACKET_H

#include "sdk/libgpu.h"
#include "shared/dungeon_effect_views.h"

/* UNION: The drawers of linked points take their packets from one cursor, by turns a point tile and the
 * drawing-mode packet that follows it. Both are three words long. */
typedef union LinkedPointPacket {
    PointPacket point;
    DR_MODE mode;
} LinkedPointPacket;

#endif
