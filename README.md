# STM32 Bare-Metal Development Setup (WSL + ST-Link)

## 1. Install USB/IP Support on Windows

Open **PowerShell as Administrator**:

```powershell
winget install dorssel.usbipd-win
```

---

## 2. List Connected USB Devices

```powershell
usbipd list
```

Find the ST-Link device BUSID.

Example:

```text
1-4  STMicroelectronics STLINK-V3
```

---

## 3. Bind ST-Link Device

```powershell
usbipd bind --busid <BUSID>
```

Example:

```powershell
usbipd bind --busid 1-4
```

---

## 4. Attach ST-Link to WSL

```powershell
usbipd attach --wsl --busid <BUSID>
```

Example:

```powershell
usbipd attach --wsl --busid 1-4
```

---

# Inside WSL

## 5. Verify USB Detection

```bash
lsusb
```

Expected output:

```text
STMicroelectronics STLINK-V3
```

---

## 6. Install ARM Toolchain and Debugging Tools

```bash
sudo apt update

sudo apt install -y \
    make \
    gcc-arm-none-eabi \
    stlink-tools \
    usbutils \
    gdb-multiarch \
    openocd
```

---

## 7. Verify ST-Link Installation

```bash
st-flash --version
```

---

## 8. Verify OpenOCD Connection

```bash
openocd -f interface/stlink.cfg -f target/stm32h7x.cfg
```

Expected output:

```text
Info : STLINK V3...
Info : Cortex-M7 processor detected
Info : Listening on port 3333 for gdb connections
```

---

## 9. Flash Firmware

```bash
make flash
```

---

## 10. Start VSCode Debugging

Update `launch.json`:

```json
"configFiles": [
    "interface/stlink.cfg",
    "target/stm32h7x.cfg"
]
```

Then press:

```text
F5
```

to start debugging.
