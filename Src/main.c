#include "logger.h"

logger_action_t action = LOGGER_DROP_WHEN_FULL;

static struct usart_config usart_config = {
		.baud_rate = BAUD_RATE_9600,
		.word_size = USART_DATA_BITS_8,
		.stop_bits = USART_STOP_BITS_1,
};

static usart_instance_t usart_instance_used = USART_INSTANCE_1;
static USART_TypeDef* usart_instance_handle;

int main() {
	logger_init(action);
	printf("Logger initialized successfully\r\n");
	printf("Multiple USART instances implementation Example \r\n");

	usart_init(usart_instance_used);
	usart_instance_handle = usart_get_handle(usart_instance_used);
	usart_set_config(&usart_config, usart_instance_handle);

	printf("USART configuration set successfully \n");

	printf("Dropped count is %lu", get_dropped_messages());
	while(1);
}
