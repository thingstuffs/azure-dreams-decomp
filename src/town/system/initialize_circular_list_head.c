#include "common.h"
#include "sdk/libc.h"
#include "town/scene.h"
#include "town/scene/collision.h"

/* Clear the sentinel and link its head to itself. */
void initialize_circular_list_head(void) {
    SceneCollider *head = &town_actor_control.collider.head;

    memset(&town_actor_control, 0, sizeof(town_actor_control));
    head->prev = head;
    head->next = head;
}
