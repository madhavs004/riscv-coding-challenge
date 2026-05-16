# UART Communication Coding Challenge

This is my submission for the LFX Mentorship coding challenge: **RISC-V ACT Framework Enablement and M-Mode Firmware Validation on Hardware Board**.

The goal of this project is to create a C program that can talk to a hardware board over a UART serial port on Linux.

## What the program does
My program (`uart_comm.c`) does the following:
1. Opens a serial device (like `/dev/ttyUSB0`).
2. Configures the port settings like baud rate, 8N1 (8 data bits, no parity, 1 stop bit), and raw mode so the data doesn't get messed up by the OS.
3. Sends a "Hello RISC-V" test message.
4. Uses the `poll()` system call to wait for a response with a 2-second timeout so the program doesn't hang forever if nothing is sent back.
5. Prints whatever it receives to the console and handles errors using `perror()`.

## How to Compile
You can use the included `Makefile` or just run this command in your terminal:

```bash
gcc -Wall uart_comm.c -o uart_comm
```

## How to Run
By default, the program tries to use `/dev/ttyUSB0` at `115200` baud. You can also pass your own arguments:

```bash
# Using defaults
./uart_comm

# Using custom device and baud rate
./uart_comm /dev/ttyS0 9600
```

## How I tested it
I tested the code using a tool called `socat` to create virtual serial ports. This let me test both sending and receiving data without needing the actual hardware board plugged in.

1. Create virtual ports: `socat -d -d pty,raw,echo=0 pty,raw,echo=0`
2. Run the program on one port: `./uart_comm /dev/pts/1`
3. Send data to the other port from another terminal: `echo "Hello back" > /dev/pts/2`

---
**Submitted by:** Madhav
**Project:** RISC-V ACT Framework Enablement (10xEngineers)
