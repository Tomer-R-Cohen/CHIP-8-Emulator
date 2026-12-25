# CHIP-8 Emulator

CHIP-8 is a simple interpreted virtual machine and programming language created in the mid-1970s.

This project is an emulator for CHIP-8, written in C++.

## CHIP-8 Description

### 16 8-bit Registers

CHIP-8 has 16 8-bit registers, labeled V0 to VF. Register VF is a bit special: it is used as a flag to hold information about arithmetic operations and sprite collisions.

### 4 KB Memory

CHIP-8 has 4096 bytes of memory, with the following memory layout:

- `0x000-0x1FF`: Originally reserved for the CHIP-8 interpreter, but in our modern emulator, this area is mostly unused, except for the built-in characters.
- `0x050-0x09F`: Storage space for the 16 built-in characters (0 through F).
- `0x200-0xFFF`: Instructions and data from the ROM are stored starting at `0x200`, and anything left after the ROM's space is free to use.

### 16-bit Index Register

The Index Register is a special register used to store memory addresses for use in operations.

### 16-bit Program Counter

The Program Counter is a special register that holds the address of the next instruction.

### 16-level Stack

CHIP-8 traditionally uses a 16-level stack and a stack pointer. This project avoids using an explicit stack pointer and instead uses the stack provided by the C++ standard library, without enforcing a fixed stack depth.

### 8-bit Delay and Sound Timers

CHIP-8 has a simple timer used for timing. If the timer value is zero, it stays zero. If it is loaded with a nonzero value, it decrements at a rate of 60 Hz.

CHIP-8 also has another simple timer used for sound. Its behavior is the same (decrementing at 60 Hz if nonzero), but a single tone is emitted when it is nonzero. Programmers use this for simple sound generation.

This project implements the sound timer but does not use it to emit any sound.

### 16 Input Keys

CHIP-8 has 16 input keys that match the first 16 hexadecimal values: 0 through F. Each key is either pressed or not pressed. The keys are mapped to a modern QWERTY keyboard.

### 64x32 Monochrome Display Memory

CHIP-8 has an additional memory buffer used for storing the graphics to display. It is 64 pixels wide and 32 pixels high. Each pixel is either on or off, so only two colors can be represented.

## Rendering

Rendering the CHIP-8 output is done using the SDL3 library, with a simple conversion of the CHIP-8 display pixels to the RGBA8888 format.

## Prerequisites

- C++20-compatible compiler
- SDL3 development library

## Testing

Testing was done using the binaries in the `tests` folder.
