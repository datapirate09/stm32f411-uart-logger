#include "logger.h"

int main() {
	logger_init();
	printf("Logger First Non-Blocking Implementation \r\n");
	printf("Logger initialized successfully\r\n");
	printf("Logger Implemented with a ring buffer and a non blocking implementation. \r\n");
	for (uint16_t i=0;i<1000;i++) {
		printf("Logger Test Run %d\r\n", i);
	}
	while(1);
}
