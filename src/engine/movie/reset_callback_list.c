#include "common.h"

#include "engine/movie.h"



/* Clears the object's field at offset 0x14. */
void reset_callback_list(MovieListNode *list) {
    list->next = 0;
}
