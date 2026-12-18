# STM32 Lab 2 — Variant 1

## Main application code

- `main.c`: identical preview of `src/main.c` — GPIO, EXTI, SysTick and LED output.
- `controls.c` and `controls.h`: identical previews from `src/` — button and blink state logic.
- `syscalls.c`: identical preview of `src/syscalls.c`.

NUCLEO-F429ZI with six external LEDs on D2–D7. B1 selects LED 1 → 2 → 3 → 4 → 5 → 6 → 1. Short B2 presses select 0.2 → 0.8 → 1.3 Hz; holding B2 for about 2 seconds switches blinking/steady mode. External B2 is on D8 / PF12; it is separate from the board's RESET button.

## Complete project

Download and extract **STM32_Lab2_Variant1.zip**. Open `STM32_Lab2_Variant1/stm32第2次作业.code-workspace` in VS Code. The archive includes sources, CMSIS, startup/linker files, build/flash scripts, existing ELF/HEX/BIN, MCUViewer configurations and wiring instructions. Reports and unrelated screenshots are omitted.

Build in the extracted directory with `powershell.exe -NoProfile -ExecutionPolicy Bypass -File ./build-firmware.ps1 all`. Configure your installed Arm GNU toolchain if necessary. ELF: `build/stm32_lab2_variant1.elf`. Open `stm32第2次作业_MCU.mcuvproj` and select the ELF from the same build as the flashed firmware. Consult `接线步骤.md` and `MCUViewer使用步骤.md` inside the archive.

Root-level source files in this folder are previews, not the full build tree. Files were copied unchanged from the user's desktop assignment folder. Existing firmware is supplied as found; no new hardware test is claimed. Third-party files and licences remain in the archive; no new blanket licence is assigned to them.
