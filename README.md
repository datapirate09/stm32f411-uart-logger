# STM32F411 Non-Blocking UART Logger

A register-level (CMSIS only, **no HAL**) logger for the STM32F411RE. It also incorporates the functionality of multiple USART instances at once. An example application
provides the usage of instance USART Instance 1 for transmitting a buffer of 1024 Bytes and parallelly USART Instance 2 is used as a logger.

Built and tested on a **NUCLEO-F411RE**, where USART2 (PA2/PA3) is wired to the ST-LINK virtual COM port, so no extra USB-UART adapter is needed.


## Features

- Register-level multiple USART instance driver (clock, GPIO alternate function, baud rate, word size, stop bits)
- Provides both blocking and non-blocking USART transmits.
- Interrupt-driven transmit using the `TXE` flag and `TXEIE` interrupt enable
- Fixed-size ring buffer between the logger and the ISR
- `printf` support through a retargeted `_write()`
- Baud rate register (`BRR`) computed from the baud rate and the USART clock, with round-to-nearest

## How the logger works

```
printf() -> _write() -> ring buffer (head) -> USART2 ISR (tail) -> DR -> PA2 -> ST-LINK VCP -> PC
```

1. `printf` calls `_write()` in `logger.c`.
2. `_write()` copies the bytes into the ring buffer. This is the only place `head` is moved.
3. `_write()` then sets `TXEIE` in `USART2->CR1`. On an idle line `TXE` is already 1, so the interrupt fires straight away. The USART interrupt is level-sensitive, so no separate "first byte" path is needed.
4. `USART2_IRQHandler` pops one byte from the buffer and writes it to `DR`. This is the only place `tail` is moved. It repeats on every `TXE` interrupt.
5. When the buffer is empty, the ISR clears `TXEIE`, which stops further interrupts.

### Ring buffer design

- Indices are wrapped at the buffer size (`% RING_BUFFER_SIZE`).
- One slot is kept unused, so `head == tail` always means **empty** and never **full**. Usable capacity is `RING_BUFFER_SIZE - 1`.
- **One writer per variable:** the logger writes only `head`, the ISR writes only `tail`. Each side only reads the other's index, so no shared counter or flag is updated from two contexts.
- `write_data()` checks that the **whole message** fits before copying anything, so messages are never stored partially.
- When the buffer is full, `_write()` retries until the ISR has freed enough space (blocking policy).

## File layout

| File | Purpose |
|------|---------|
| `usart.c / usart.h` | USART2 init, config (word size, stop bits, baud), TX kick, `USART2_IRQHandler` |
| `logger.c / logger.h` | Logger setup, `_write()` retarget for `printf`, pushes data into the buffer |
| `ring_buffer.c / ring_buffer.h` | Ring buffer: `buffer_init()`, `write_data()`, `read_data()` |
| `main.c` | Test program |

## Configuration

Settings live in the `usart_logger_config` struct in `logger.c`:

```c
static struct usart_logger_config logger_config = {
    .baud_rate = BAUD_RATE_9600,
    .word_size = USART_DATA_BITS_8,
    .stop_bits = USART_STOP_BITS_1,
};
```

Notes:

- Call `logger_init()` before the first `printf`.

## Testing done

- Several back-to-back `printf` calls: all lines are printed, in order.
- A 1000-iteration print loop that fills the buffer and exercises the wait-when-full path: all lines present with no gaps or garbled text.

## References

- RM0383: STM32F411xC/E reference manual
- STM32F411xC/E datasheet (pinout and alternate function table)
- UM1724: STM32 Nucleo-64 boards (MB1136)


