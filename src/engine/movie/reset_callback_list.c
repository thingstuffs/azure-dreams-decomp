#include "common.h"

#include "engine/movie.h"

void reset_callback_list(MovieListNode *list) {
    list->next = NULL;
}
