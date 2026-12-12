#include "common.h"
#include "sdk/libc.h"
#include "shared/entity.h"
#include "town/minigame/keima.h"
#define CURRENT_ZONE(F) (race_track_collision_zones[*zone_id].F)
#define OLD_ZONE(F) (race_track_collision_zones[old_zone].F)
#define CANDIDATE_ZONE(F) (race_track_collision_zones[candidate].F)

#define PUSH(PUSH_Y, PUSH_X)            \
    abs_dx = actor->velocity_x.v;                 \
    abs_dy = actor->velocity_y.v;                 \
    if (abs_dx < 0) {                   \
        abs_dx = -abs_dx;               \
    }                                   \
    if (abs_dy < 0) {                   \
        abs_dy = -abs_dy;               \
    }                                   \
    if (abs_dy < abs_dx) {              \
        *offset_y += (PUSH_Y);          \
    } else {                            \
        *offset_x += (PUSH_X);          \
    }                                   \
    break;

/* Resolve actor collisions against zone boundaries and linked boxes. */
s32 resolve_actor_zone_collisions(ObjectPosition *actor, s16 *zone_id, s32 *offset_x, s32 *offset_y) {
    s32 candidate;
    s32 box_id;
    u32 old_zone;
    s32 abs_dx;
    s32 abs_dy;
    s32 velocity;
    s32 vz;
    s32 zone_kind;
    s32 edge_x;
    s32 box_width;
    s32 edge_delta;
    s32 edge_coord;
    s32 edge_coord_2;
    s32 zone_y_or_address;
    s32 actor_role_x;
    s32 actor_role_y;
    s32 height_or_box_y;
    RaceTrackZone *zone_table;
    RaceTrackZone *current;

    candidate = 0;
    box_id = *zone_id + 1;
    while (box_id >= *zone_id - 1) {
        candidate = (box_id + 16) % 16;
        if (actor->x.w.i >= CANDIDATE_ZONE(x)) {
            if (actor->y.w.i >= CANDIDATE_ZONE(y)) {
                if (CANDIDATE_ZONE(x) + CANDIDATE_ZONE(w) >= actor->x.w.i) {
                    if (CANDIDATE_ZONE(y) + CANDIDATE_ZONE(h) >= actor->y.w.i) {
                        goto zone_found;
                    }
                }
            }
        }
        box_id--;
    }
check_zone:
    if (candidate < 0) {
        zone_table = race_track_collision_zones;
        zone_y_or_address = (s32)&zone_table[*zone_id];
        current = (RaceTrackZone *)zone_y_or_address;
        box_id = current->box_index;
        if (box_id >= 0 && actor->z.w.i >= -32) {
            {
                RaceTrackBox *linked_box;
                velocity = (s32)race_track_linked_boxes;
                zone_kind = box_id << 3;
                linked_box = (RaceTrackBox *)(((u8 *)velocity) + zone_kind);
                candidate = (s32)linked_box;
            }
            {
                s32 box_x;
                RaceTrackBox *box;
                box = (RaceTrackBox *)candidate;
                actor_role_x = actor->x.w.i;
                box_x = box->x;
                if (actor_role_x >= box_x) {
                    actor_role_y = actor->y.w.i;
                    height_or_box_y = box->y;
                    if (actor_role_y >= height_or_box_y) {
                        if (box_x + box->w >= actor_role_x) {
                            if (height_or_box_y + box->h >= actor_role_y) {
                                if (current->kind == 0) {
                                    *offset_y -= actor->velocity_y.v;
                                    velocity = actor->velocity_y.v;
                                    if (velocity > 0) {
                                        actor->y.w.i = box->y;
                                        do {
                                            return 2;
                                        } while (0);
                                    }
                                    if (velocity < 0) {
                                        actor->y.w.i = box->y + box->h;
                                        do {
                                            return 2;
                                        } while (0);
                                    }
                                    if (abs(actor->y.w.i - box->y) < abs(box->y + box->h - actor->y.w.i)) {
                                        actor->y.w.i = (u16)box->y;
                                        return 2;
                                    }
                                    actor->y.w.i = (u16)box->y + (u16)box->h;
                                    return 2;
                                } else {
                                    *offset_x -= actor->velocity_x.v;
                                    velocity = actor->velocity_x.v;
                                    if (velocity > 0) {
                                        edge_x = (u16)box->x;
                                    } else if (velocity < 0) {
                                        edge_x = (u16)box->x;
                                        edge_delta = (u16)box->w;
                                        edge_x = edge_x + edge_delta;
                                    } else {
                                        edge_delta = abs(actor->x.w.i - box->x);
                                        edge_x = abs(box->x + box->w - actor->x.w.i);
                                        edge_delta = edge_delta < edge_x;
                                        edge_x = (u16)box->x;
                                        box_width = (u16)box->w;
                                        if (!edge_delta) {
                                            edge_x = edge_x + box_width;
                                        }
                                    }
                                    actor->x.w.i = edge_x;
                                    return 2;
                                }
                            }
                        }
                    }
                }
            }
        }
        zone_kind = CURRENT_ZONE(kind);
        switch (zone_kind) {
zone_found:
        *zone_id = candidate;
        candidate = -1;
        goto check_zone;

        case 2:
        {
            s32 collision_delta;
            s32 zone_x;
            s32 actor_x;
            s32 edge_y_2;
            s32 neg_x;
            actor_role_x = actor->y.w.i;
            zone_y_or_address = CURRENT_ZONE(y);
            zone_x = CURRENT_ZONE(x);
            actor_x = actor->x.w.i;
            edge_y_2 = zone_y_or_address + 0x100;
            old_zone = zone_x + edge_y_2;
            neg_x = -actor_x;
            collision_delta = neg_x + old_zone;
            collision_delta = actor_role_x - collision_delta;
            edge_coord = zone_y_or_address - 0x70;
            if (collision_delta < 0) {
                PUSH(0x80000, 0x80000)
            }
            collision_delta = CURRENT_ZONE(w);
            height_or_box_y = CURRENT_ZONE(h);
            collision_delta = zone_x + collision_delta + edge_coord;
            old_zone = collision_delta + height_or_box_y;
            collision_delta = neg_x + old_zone;
            collision_delta = actor_role_x - collision_delta;
            if (collision_delta > 0) {
                PUSH(-0x100000, -0x100000)
            }
        }
        return 0;

        case 3:
        {
            s32 collision_delta;
            s32 actor_y;
            RaceTrackZone *zone_data;
            zone_data = race_track_collision_zones;
            height_or_box_y = *zone_id;
            actor_role_y = actor->x.w.i;
            actor_y = actor->y.w.i;
            edge_coord = zone_data[height_or_box_y].x;
            collision_delta = zone_data[height_or_box_y].w;
            vz = zone_data[height_or_box_y].y;
            velocity = edge_coord + collision_delta;
            collision_delta = velocity - 0x100;
            old_zone = vz - collision_delta;
            collision_delta = actor_role_y + old_zone;
            collision_delta = actor_y - collision_delta;
            edge_coord = edge_coord + 0x70;
            if (collision_delta < 0) {
                PUSH(0x80000, -0x80000)
            }
            collision_delta = zone_data[height_or_box_y].h;
            old_zone = ((s32)(vz + collision_delta)) - edge_coord;
            collision_delta = actor_role_y + old_zone;
            collision_delta = actor_y - collision_delta;
            if (collision_delta > 0) {
                PUSH(-0x100000, 0x100000)
            }
        }
        return 0;

        case 4:
        {
            s32 current_zone;
            s32 zone_x;
            s32 actor_y;
            s32 actor_x;
            RaceTrackZone *zone_data;
            s32 d4_1;
            s32 d4_2;
            s32 d4_3;
            s32 d4_4;
            zone_data = race_track_collision_zones;
            current_zone = *zone_id;
            actor_x = actor->x.w.i;
            actor_y = actor->y.w.i;
            zone_y_or_address = zone_data[current_zone].y;
            zone_x = zone_data[current_zone].x;
            d4_1 = zone_y_or_address + zone_data[current_zone].h;
            edge_coord_2 = zone_x + 0x100;
            old_zone = d4_1 - edge_coord_2;
            d4_2 = actor_x + old_zone;
            d4_2 = actor_y - d4_2;
            edge_coord = zone_y_or_address + 0x70;
            if (d4_2 > 0) {
                PUSH(-0x100000, 0x100000)
            }
            d4_3 = zone_x + zone_data[current_zone].w;
            old_zone = edge_coord - d4_3;
            d4_4 = actor_x + old_zone;
            d4_4 = actor_y - d4_4;
            if (d4_4 < 0) {
                PUSH(0x200000, -0x200000)
            }
        }
        return 0;

        case 5:
        {
            s32 zone_width;
            s32 zone_y;
            s32 neg_x;
            s32 actor_y;
            s32 collision_x;
            s32 d5_1;
            s32 d5_2;
            s32 d5_3;
            s32 d5_4;
            zone_y = CURRENT_ZONE(y);
            zone_width = CURRENT_ZONE(w);
            vz = CURRENT_ZONE(x);
            d5_1 = zone_y + zone_width;
            collision_x = vz - 0x100;
            d5_1 = d5_1 + collision_x;
            old_zone = d5_1 + zone_width;
            neg_x = -actor->x.w.i;
            actor_y = actor->y.w.i;
            d5_2 = neg_x + old_zone;
            d5_2 = actor_y - d5_2;
            if (d5_2 > 0) {
                PUSH(-0x100000, -0x100000)
            }
            d5_3 = zone_y + vz;
            old_zone = d5_3 + 0x70;
            d5_4 = neg_x + old_zone;
            d5_4 = actor_y - d5_4;
            if (d5_4 < 0) {
                PUSH(0x200000, 0x200000)
            }
        }
        return 0;

        case 1:
        case 0:
            return 0;
        default:
            break;
        }
        *offset_x -= actor->velocity_x.v * 3;
        *offset_y -= actor->velocity_y.v * 3;
        return 1;

    }

    old_zone = *zone_id;
    if (OLD_ZONE(kind) != 1) {
        s32 actor_x = actor->x.w.i;
        s32 zone_x = OLD_ZONE(x);
        if (actor_x < zone_x) {
            actor->x.w.i = OLD_ZONE(x) + 8;
        } else if (zone_x + OLD_ZONE(w) < actor_x) {
            actor->x.w.i = OLD_ZONE(x) + OLD_ZONE(w) - 8;
        }
        *offset_x -= actor->velocity_x.v * 3;
    }
    if (OLD_ZONE(kind) != 0) {
        s32 actor_y = actor->y.w.i;
        s32 zone_y = OLD_ZONE(y);
        if (actor_y < zone_y) {
            actor->y.w.i = OLD_ZONE(y) + 8;
        } else if (zone_y + OLD_ZONE(h) < actor_y) {
            actor->y.w.i = OLD_ZONE(y) + OLD_ZONE(h) - 8;
        }
        *offset_y -= actor->velocity_y.v * 3;
    }
    {
        s32 scratch;
        s32 current_zone;
        current_zone = *zone_id;
        box_id = current_zone + 1;
    }
    if (box_id >= *zone_id - 1) {
        zone_y_or_address = (s32)race_track_collision_zones;
        do {
            RaceTrackZone *candidate_zones;

            candidate = (box_id + 16) % 16;
            candidate_zones = (RaceTrackZone *)zone_y_or_address;
            if (actor->x.w.i >= candidate_zones[candidate].x) {
                if (actor->y.w.i >= candidate_zones[candidate].y) {
                    if (candidate_zones[candidate].x + candidate_zones[candidate].w >= actor->x.w.i) {
                        if (candidate_zones[candidate].y + candidate_zones[candidate].h >= actor->y.w.i) {
                            *zone_id = candidate;
                        }
                    }
                }
            }
            box_id--;
        } while (box_id >= *zone_id - 1);
    }
    return 2;
}
