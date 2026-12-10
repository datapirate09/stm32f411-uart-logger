#include <stdio.h>
#include <stdint.h>


#define RING_BUFFER_SIZE 150

typedef enum {
	WRITE_SUCCESS = 0,
	WRITE_FAIL_SPACE_UNAVAILABLE = 1,
} write_data_status_t;

typedef enum {
	READ_SUCCESS = 0,
	READ_FAIL_SPACE_EMPTY = 1,
} read_data_status_t;


void buffer_init(void);
write_data_status_t write_data(char* ptr, uint16_t data_size);
read_data_status_t read_data(char* data);
