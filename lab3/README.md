# STM32 Lab 3 — Variant 1

Регулируемый генератор периодических световых импульсов / Adjustable light pulse generator.

## Hardware and functions

- NUCLEO-F429ZI, STM32F429ZI, HSI 16 MHz.
- Potentiometer: ends to **3V3** and **GND**, wiper to **A0 / PA3 / ADC1_IN3**. A 10 kΩ linear potentiometer is recommended.
- Green LD1 **PB0**: pulse output; blue LD2 **PB7**: manual mode; red LD3 **PB14**: fixed mode.
- **B1 USER / PC13** switches modes after a stable 30 ms press. Release before pressing again.
- Manual range **0.5–5 Hz**; fixed **2 Hz**. These are project parameters, not numerical limits specified in the teacher's task sheet.
- TIM2 interrupts toggle the LED. PSC=15999 gives 1 kHz counter ticks. SysTick only supplies a 1 ms time base.

## Open and build the complete project

The complete, self-contained source tree, CMSIS dependencies and their original licences, startup and linker files, build scripts, firmware and MCUViewer configuration are inside **STM32_Lab3_Variant1.zip**. Download and extract this archive first. The root-level main.c and app_config.h are identical read-only previews of the two application files; the repository root alone is not a standalone build tree.

1. Extract `STM32_Lab3_Variant1.zip` without separating its contents.
2. Open `STM32_Lab3_Variant1/CourseworkVariant1.code-workspace` in VS Code.
3. Install/use an Arm GNU toolchain, GNU Make and a supported ST-LINK programmer. Configure paths if your computer differs.
4. In the extracted project directory, run `powershell.exe -NoProfile -ExecutionPolicy Bypass -File ./build-firmware.ps1 all`.
5. Connect the ST-LINK USB port, disconnect other debugging sessions, then run `./build-firmware.ps1 flash`.
6. Open `CourseworkVariant1.mcuvproj` in MCUViewer, select the actual ST-LINK, choose `build/coursework_variant1.elf` from the same build, refresh symbol addresses and connect.

## Demonstration

Start with B1 released. In manual mode, rotate the potentiometer and observe ADC, target frequency, ARR and pulse period. Press B1 once to select fixed mode (red on, blue off); the output is about 2 Hz. ADC continues to be read, but does not change the fixed output. Press again to return to the current potentiometer setting.

Important symbols: `g_adc_raw`, `g_manual_frequency_millihz`, `g_target_frequency_millihz`, `g_target_arr`, `g_fixed_mode`, `g_signal_on`, `g_manual_led`, `g_fixed_led`, `g_button_events`, `g_timer_interrupts`, `g_fault`.

`f_mHz = 500 + round(ADC * 4500 / 4095)`; `ARR = round(500000 / f_mHz) - 1`. Two toggles make one full LED cycle. Example ARR values: 999 at 0.5 Hz, 249 at 2 Hz, 99 at 5 Hz.

## Diagrams and measurements

![Wiring](wiring.png)

![Algorithm](flow.png)

The eight original MCUViewer traces from 2026-12-16 are in **MCUViewer_Results.zip**. Cursor estimates include 0.505/0.518 Hz near the lower range, 4.900/4.920 Hz near the upper range, and 2.029 Hz near fixed 2 Hz. These are SWD-read software-variable traces; they are not independent electrical oscilloscope measurements. Sampling, cursor placement, changing ADC values and the HSI clock can affect the measured period.

## Publication history and licences

This repository publishes the existing project and then its actual diagrams/measurement materials. Publication commits do not reconstruct or backdate earlier development history. Retained CMSIS third-party licences are included inside the complete project archive. No blanket licence is assigned to third-party material by this README.
