#pragma once
#include <stdbool.h>
#include <stdint.h>

void web_start(void);
void web_stop(void);
bool web_exit_requested(void);
int64_t web_last_activity_us(void);
