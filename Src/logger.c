#include "logger.h"
#include "ring_buffer.h"
#include <stddef.h>

static struct usart_logger_config logger_config = {
		.baud_rate = BAUD_RATE_9600,
		.word_size = USART_DATA_BITS_8,
		.stop_bits = USART_STOP_BITS_1,
};

static usart_instance_t logger_instance = USART_INSTANCE_2;
static USART_TypeDef* logger_handle;

void logger_init(void) {
	usart_init(logger_instance);
	logger_handle = usart_get_handle(logger_instance);
	usart_set_config(&logger_config, logger_handle);
	buffer_init();
}

int _write(int file, char *ptr, int len) {
	if (logger_handle == NULL) {return len;}
	(void)file;
	write_data_status_t status = 1;
	while (status != WRITE_SUCCESS) {
		status = write_data(ptr, (uint16_t)len);
	}
	usart_logger_transmit_data(logger_handle);

    return len;
}
