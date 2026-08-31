# PID Tuning Firmware (PID_tuningFW)

STM32 firmware for an embedded PID control loop that streams live telemetry and accepts live gain updates (**Kp**, **Ki**, **Kd**) over a USB Virtual COM Port (CDC). It is designed to be driven by the companion desktop GUI, [PID_tuner](https://github.com/shadidaana/PID_tuner), for real-time plotting and interactive tuning.

---

## Overview

This project runs on an STM32F407VGTX (STM32F4 series) target and exposes a USB CDC (Virtual COM Port) interface. Over that link it:

- Streams process variable (PV) and setpoint (SP) telemetry at high rate for live plotting on the host.
- Accepts updated **Kp**, **Ki**, **Kd** gains from the host without stopping or resetting the control loop.

The project is built with **STM32CubeIDE** and configured through **STM32CubeMX** (`.ioc` file included).

---

## Related Repository

The host-side desktop application that connects to this firmware, plots live data, and lets you tune PID gains interactively is here:

**[PID_tuner](https://github.com/shadidaana/PID_tuner)** — Python/Tkinter GUI, connects over serial (the USB CDC port this firmware exposes).

Use both repositories together: flash this firmware to the board, then run PID_tuner on your PC and connect to the board's virtual COM port.

---

## Hardware / Toolchain Requirements

- STM32F407VGTX-based board (or a board using the same MCU family; adjust the linker scripts/pin configuration if you use a different target).
- USB cable (Micro-USB/USB-C depending on your board) wired to the **USB_OTG_FS** peripheral, used as the USB CDC (Virtual COM Port) link to the host.
- [STM32CubeIDE](https://www.st.com/en/development-tools/stm32cubeide.html) (project includes `.project`, `.cproject`, and `.settings` for Eclipse/CubeIDE import).
- [STM32CubeMX](https://www.st.com/en/development-tools/stm32cubemx.html) (bundled with CubeIDE) if you want to regenerate or modify peripheral configuration from `USB_CDC.ioc`.
- Relevant Software Packs installed in CubeMX (see below).

---

## Peripheral Configuration (STM32CubeMX)

The board is configured via the `USB_CDC.ioc` file included in this repository. If you need to recreate or modify the configuration from scratch, follow these steps in CubeMX:

### 1. Create the project and configure the clock

- Create a new STM32 project for your target MCU.
- In the **RCC** tab, enable the external clock source (HSE).
- In **Clock Configuration**, set the system clock to the maximum supported frequency for your part.

### 2. Configure STM32 as a USB CDC Device (Virtual COM Port)

**Enable the USB peripheral:**

- Go to **Connectivity → USB_OTG_FS**
- Set **Mode: Device_Only**
- Keep the default parameters in **Configuration**

**Enable the USB Device middleware:**

- Go to **Middleware and Software Packs → USB_DEVICE**
- Set **Class for FS IP: Communication Device Class (Virtual Port Com)**
- Keep the default parameters in **Configuration**

> If `USB_DEVICE` (or other required middleware) isn't listed, install it first from **Software Packs** in CubeMX before enabling it.

### 3. TinyML support (experimental, not yet integrated)

> **Status:** Not yet integrated with the GUI, and the on-device inference method has not yet been verified. This is included for reference/future work only.

- Go to **Middleware and Software Packs → X-CUBE-AI**
- Check the box beside **Artificial Intelligence (X-CUBE-AI)** to enable it

As with USB_DEVICE, install the X-CUBE-AI pack from **Software Packs** first if it doesn't already appear in your CubeMX installation.

### 4. Generate code

Once the peripherals above are configured, generate the project code from CubeMX (or re-generate, if editing `USB_CDC.ioc` for an existing project) and rebuild in STM32CubeIDE.

---

## Building and Flashing

1. Open **STM32CubeIDE**.
2. **File → Open Projects from File System...** and select this repository's root folder (it contains the `.project`/`.cproject` files needed for import).
3. Build the project (**Project → Build Project**).
4. Connect your board via ST-Link (or onboard debugger) and USB.
5. Flash/debug using the included **USB_CDC Debug.launch** configuration, or **Run → Debug** / **Run → Run**.

---

## Using It With the GUI

1. Flash this firmware to the board.
2. Connect the board to your PC via the USB_OTG_FS port — it will enumerate as a Virtual COM Port (CDC).
3. Install and launch [PID_tuner](https://github.com/shadidaana/PID_tuner) on your PC.
4. Select the board's serial port in the GUI and connect.
5. Adjust **Kp**, **Ki**, **Kd** live and observe the process variable vs. setpoint response in the plot.

See the [PID_tuner README](https://github.com/shadidaana/PID_tuner#readme) for GUI installation and usage details.

---

## License

This project is released under the MIT License unless stated otherwise.

## Author

**Shadi Daana**
GitHub: <https://github.com/shadidaana>
