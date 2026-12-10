# STM32F411 Non-Blocking UART Logger

A small, register-level (CMSIS only, **no HAL**) logger for the STM32F411RE. `printf` output is copied into a ring buffer and sent out over USART2 by a TXE interrupt, so logging calls return without waiting for the UART.

Built and tested on a **NUCLEO-F411RE**, where USART2 (PA2/PA3) is wired to the ST-LINK virtual COM port, so no extra USB-UART adapter is needed.

## Features

- Register-level USART2 driver (clock, GPIO alternate function, baud rate, word size, stop bits)
- Interrupt-driven transmit using the `TXE` flag and `TXEIE` interrupt enable
- Fixed-size ring buffer between the logger and the ISR
- `printf` support through a retargeted `_write()`
- Baud rate register (`BRR`) computed from the baud rate and the USART clock, with round-to-nearest

## How it works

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

## Hardware setup

- **Board:** NUCLEO-F411RE (STM32F411RET6)
- **UART:** USART2, TX on **PA2** (AF7). RX is not used.
- **Connection:** USB cable to the ST-LINK connector. The board enumerates a virtual COM port.
- **Solder bridges:** the defaults (SB13 and SB14 closed, SB62 and SB63 open) connect PA2/PA3 to the ST-LINK. See UM1724 (STM32 Nucleo-64 boards, MB1136) if you have changed them.
- **Terminal settings:** match the logger config, currently **9600 baud, 8 data bits, no parity, 1 stop bit**.

## Configuration

Settings live in the `usart_logger_config` struct in `logger.c`:

```c
static struct usart_logger_config logger_config = {
    .baud_rate = BAUD_RATE_9600,
    .word_size = USART_DATA_BITS_8,
    .stop_bits = USART_STOP_BITS_1,
};
```

Other settings to review:

- `USART_CLOCK`: the clock feeding USART2 (PCLK1). It must match your clock setup. With no clock configuration code, the MCU runs from the 16 MHz HSI, so this is `16000000U`. If you configure the PLL or the APB1 prescaler, update it, otherwise the baud rate will be wrong.
- `RING_BUFFER_SIZE`: size of the log buffer in bytes. Usable capacity is one byte less.

## Usage

```c
#include "logger.h"

int main(void) {
    logger_init();

    printf("Logger initialized\r\n");
    for (uint16_t i = 0; i < 1000; i++) {
        printf("Logger Test Run %u\r\n", i);
    }

    while (1) { }
}
```

Notes:

- Call `logger_init()` before the first `printf`.
- End messages with `\r\n`. Most terminals need the carriage return, and a newline also lets stdio flush its buffer.
- Don't let `main` return right after printing, or bytes still in the buffer may never be sent.

## Testing done

- Several back-to-back `printf` calls: all lines are printed, in order.
- A 1000-iteration print loop that fills the buffer and exercises the wait-when-full path: all lines present with no gaps or garbled text.

## Known limitations

This is a first working version, and it has these known gaps:

- **No critical section.** The logger sets `TXEIE` (`CR1 |= ...`, a read-modify-write) without disabling interrupts, and `_write()` pushes and kicks without protection. This is only safe if **logging is done from the main context only**. Do **not** call `printf` or the logger from an interrupt handler, because two writers on `head` can corrupt the buffer. A PRIMASK save/restore around the push-and-kick step is planned.
- **A single message larger than `RING_BUFFER_SIZE - 1` hangs `_write()`.** The retry loop can never succeed. Keep messages shorter than the buffer, or add chunking.
- **`_write()` blocks when the buffer is full.** It can deadlock if called with interrupts masked, or from an interrupt of equal or higher priority than USART2.
- **TX only, USART2 only.** There is no RX, and the ring buffer is a single file-level instance, so a second USART or an RX buffer can't reuse it yet.
- **Fixed to 16 MHz HSI.** No clock tree setup is included.
- Messages sent while the buffer is full wait rather than being dropped, and there is no drop counter.

## Roadmap

- [ ] PRIMASK critical section around push-and-kick
- [ ] Optional non-blocking mode that drops messages when full and counts the drops
- [ ] Guard or chunking for messages larger than the buffer
- [ ] Ring buffer state in a struct, so it can be reused (second USART, RX)
- [ ] Log levels and timestamps (DWT cycle counter)
- [ ] DMA transmit (DMA1 Stream 6, Channel 4 for USART2_TX)
- [ ] RX with the IDLE line interrupt for a simple command console

## References

- RM0383: STM32F411xC/E reference manual
- STM32F411xC/E datasheet (pinout and alternate function table)
- UM1724: STM32 Nucleo-64 boards (MB1136)


