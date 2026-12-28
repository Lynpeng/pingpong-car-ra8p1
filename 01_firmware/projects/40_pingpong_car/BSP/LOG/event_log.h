#ifndef PINGPONG_EVENT_LOG_H
#define PINGPONG_EVENT_LOG_H

#include <stdbool.h>

/* Optional TF-card event log. These calls are harmless when no card is present. */
bool event_log_init(void);
bool event_log_is_enabled(void);
void event_log_event(const char *event_name, const char *value);
void event_log_close(void);

#endif

