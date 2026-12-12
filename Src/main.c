#include "logger.h"

logger_action_t action = LOGGER_DROP_WHEN_FULL;

static struct usart_config usart_config = {
		.baud_rate = BAUD_RATE_115200,
		.word_size = USART_DATA_BITS_8,
		.stop_bits = USART_STOP_BITS_1,
};

#define BUFFER_SIZE 1024

static usart_instance_t usart_instance_used = USART_INSTANCE_1;
static USART_TypeDef* usart_instance_handle;
static uint8_t tx_buffer[BUFFER_SIZE];

void fill_buffer(void);
void application_callback(void);

int main() {
	logger_init(action);
	printf("Logger initialized successfully\r\n");
	printf("Multiple USART instances implementation Example \r\n");

	fill_buffer();
	usart_init(usart_instance_used);
	usart_instance_handle = usart_get_handle(usart_instance_used);
	usart_set_config(&usart_config, usart_instance_handle);

	printf("USART configuration set successfully \n");

	usart_register_callback(usart_instance_used, &application_callback);
	printf("USART callback registered successfully \n");

	usart_transmit_data_non_blocking(usart_instance_handle, usart_instance_used, tx_buffer, sizeof(tx_buffer)/sizeof(uint8_t));

//	printf("Dropped count is %lu", get_dropped_messages());

}

void fill_buffer(void) {
	for(uint16_t i=0;i<BUFFER_SIZE;i++) {
		tx_buffer[i] = (uint8_t)(i);
	}
}

void application_callback(void) {
	printf("USART Data transmission complete\n");
}

