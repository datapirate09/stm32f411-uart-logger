#include "usart.h"

typedef enum {
	LOGGER_BLOCK_WHEN_FULL = 0,
	LOGGER_DROP_WHEN_FULL = 1,
} logger_action_t;


void logger_init(logger_action_t action);
uint32_t get_dropped_messages(void);
