/*
 * ring_buffer.c
 *
 *  Created on: 09-Dec-2026
 *      Author: srina
 */
#include "ring_buffer.h"

static uint8_t buffer[RING_BUFFER_SIZE];
static volatile uint16_t head = 0;
static volatile uint16_t tail = 0;


void buffer_init(void) {
	head = 0;
	tail = 0;
}

write_data_status_t write_data(char* ptr, uint16_t data_size) {
	if (data_size > (RING_BUFFER_SIZE - (head-tail+1)) % RING_BUFFER_SIZE) return WRITE_FAIL_SPACE_UNAVAILABLE;
	for (uint16_t i=0;i<data_size;i++) {
		buffer[head] = *(ptr + i);
		head = (head + 1) % RING_BUFFER_SIZE;
	}
	return WRITE_SUCCESS;
}

read_data_status_t read_data(char* data) {
	if (head == tail) return READ_FAIL_SPACE_EMPTY;
	*data = buffer[tail];
	tail = (tail+1) % RING_BUFFER_SIZE;
	return READ_SUCCESS;
}


