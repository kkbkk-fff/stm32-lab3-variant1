# STM32 Lab 1 — Variant 1

## Main application code

- `main.c`: identical preview of `Core/Src/main.c`.
- `init.c`: identical preview of `Core/Src/init.c`.
- `main.h` and `init.h`: identical previews of the headers in `Core/Inc/`.

NUCLEO-F429ZI. B2 cycles the number of active LEDs 1 → 2 → 3 → 1. B1 changes the selected LED/pair; in three-LED mode it switches all three on/off. The application uses a 1 ms SysTick time base and 25 ms button confirmation.

## Complete project

Download and extract **STM32_Lab1_Variant1.zip**. Open `STM32_Lab1_Variant1/variant1_MCUViewer_ready.code-workspace` in VS Code. The original folder structure, CMSIS, startup/linker files, Makefile and existing firmware files are included. Build with `make`; the target is STM32F429ZI. Configure the toolchain paths for your PC; the original Makefile references D:/Tools.

ELF inside the extracted project: `build_F429ZI/STM32F429ZI.elf`. For MCUViewer use an ELF from the same build as the firmware flashed to the board. Existing firmware is supplied as found; this upload does not claim a new hardware test.

Root-level source files in this folder are previews, not a replacement for extracting the full build tree. Source files were copied unchanged from the project referenced by the user's Lab1 desktop workspace. Third-party files and licences are retained in the archive; no new blanket licence is assigned to them.
