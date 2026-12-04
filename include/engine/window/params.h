#ifndef ENGINE_WINDOW_PARAMS_H
#define ENGINE_WINDOW_PARAMS_H

struct Container;
struct Source;
struct ScriptController;

/* Copy the template into a window parameter container. */
void copy_window_params(struct Container *container, struct Source *source);

void create_default_window_object(struct ScriptController *value);
#endif
