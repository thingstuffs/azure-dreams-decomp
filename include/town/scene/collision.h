#ifndef TOWN_SCENE_COLLISION_H
#define TOWN_SCENE_COLLISION_H

#include "shared/entity.h"

/* Collision bounds of a scene collider: offsets from its position, then sizes. */
typedef struct CollisionBounds {
    int offset_x, offset_y, offset_z;
    int size_x, size_y, size_z;
} CollisionBounds;

/* The head every member of the collider ring begins with. The ring helpers link
 * prev/next; init_scene_list_node stores position and bounds and marks it active;
 * the resolver reads other members only through these members. Body records embed it by value, some not at offset 0. */
typedef struct SceneCollider {
    /* 0x00 */ struct SceneCollider *prev;
    /* 0x04 */ struct SceneCollider *next;
    /* 0x08 */ ObjectPosition *position;
    /* 0x0C */ CollisionBounds *bounds;
    /* 0x10 */ struct SceneCollider *selected; /* the collider in contact, or the one the player acts on, such as the carried object */
    /* 0x14 */ unsigned char mode;
    /* 0x15 */ unsigned char active;
    /* 0x16 */ short angle; /* facing that the overlap filter of modes 2 and 3 compares, within 511 angle units */
} SceneCollider;

/* SceneCollider.mode determines how the player can interact with a contact. */
enum ColliderMode {
    COLLIDER_DEFAULT = 0, /* Ordinary contact, from any side */
    COLLIDER_SCRIPT = 1, /* Run the object script on directional contact and block pickup */
    COLLIDER_FACE_AND_STAND = 2, /* Check facing on overlap and return to standing after interaction */
    COLLIDER_FACE_NO_CARRY = 3, /* Require matching facing on overlap and reject carrying */
    COLLIDER_ITEM = 4, /* An item, which can be picked up */
};

/* MovingCollider indexes contacts and response flags by the face of its box. */
enum ContactFace {
    CONTACT_NO_FACE = -1, /* A diagonal heading has no single face for the pickup search */
    CONTACT_MIN_Z = 0, /* Upper face */
    CONTACT_MAX_Z = 1, /* Lower face */
    CONTACT_MIN_X = 2, /* Face toward lower X */
    CONTACT_MAX_X = 3, /* Face toward higher X */
    CONTACT_MIN_Y = 4, /* Face toward lower Y */
    CONTACT_MAX_Y = 5, /* Face toward higher Y */
    CONTACT_FACE_COUNT = 6, /* Faces of the box */
};

/* A moving collider: the head, then the per-face contact state the overlap
 * resolver and its three responses keep for the collider being moved. Each
 * response stores the other collider into the face's slot and increments the
 * face's contact count. */
typedef struct MovingCollider {
    /* 0x00 */ SceneCollider head;
    /* 0x18 */ int selected_face;
    /* 0x1C */ SceneCollider *slots[CONTACT_FACE_COUNT];
    /* 0x34 */ unsigned char response_flags[CONTACT_FACE_COUNT]; /* by face: 2 and 3 stop x (low, high), 4 and 5 stop y (low, high) */
    /* 0x3A */ unsigned char contact_counts[CONTACT_FACE_COUNT];
} MovingCollider;

/* The player's moving collider; it is also the sentinel of the collider ring. */
typedef struct TownColliderSentinel {
    MovingCollider collider;
    unsigned char queued_flags[CONTACT_FACE_COUNT];
    unsigned char pad_46[6];
} TownColliderSentinel;

extern TownColliderSentinel town_actor_control;

/* Scratchpad record at 0x1F800000. Near/far are the signed separations computed
 * for each axis; the chosen face indices select the collider's six slots. */
typedef struct CollisionScratch {
    /* 0x00 */ CollisionBounds *self_bounds;
    /* 0x04 */ SceneCollider *other;
    /* 0x08 */ ObjectPosition *other_position;
    /* 0x0C */ CollisionBounds *other_bounds;
    /* 0x10 */ int x_near, x_far;
    /* 0x18 */ int y_near, y_far;
    /* 0x20 */ int z_near, z_far;
    /* 0x28 */ unsigned char suppress_x_response, suppress_y_response, suppress_z_response, pad_2B;
    /* 0x2C */ int x_face_index, y_face_index, z_face_index;
    /* 0x38 */ int face_index;
} CollisionScratch;

enum TownOverlapAxis {
    TOWN_OVERLAP_X = 0,
    TOWN_OVERLAP_Y = 1,
    TOWN_OVERLAP_Z = 2
};

typedef struct CollisionOverlap {
    int axis;
    int penetration;
} CollisionOverlap;

void apply_collision_entry_adjustment(MovingCollider *collider, ObjectPosition *motion, CollisionScratch *scratch);

void apply_collider_y_response(MovingCollider *collider, ObjectPosition *position, CollisionScratch *scratch);

void apply_collider_z_response(MovingCollider *collider, ObjectPosition *position, CollisionScratch *scratch);

extern CollisionBounds view_reference_bounds;
int test_three_axis_box_overlap(struct CollisionBounds *box, struct ObjectPosition *position);
void stop_at_max_x(MovingCollider *collider, ObjectPosition *position, int y);
void stop_at_min_x(MovingCollider *collider, ObjectPosition *position, int y);
void stop_at_min_y(MovingCollider *collider, ObjectPosition *position, int y);
void stop_at_max_y(MovingCollider *collider, ObjectPosition *position, int y);
void stop_at_max_z(MovingCollider *collider, ObjectPosition *position, int height);

#endif
