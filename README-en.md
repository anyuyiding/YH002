[tag download]:https://github.com/Jieli-Tech/fw-AW33N_BLE_SDK/tags
[tag_badgen]:https://img.shields.io/github/v/tag/Jieli-Tech/fw-AW33N_BLE_SDK?style=plastic&logo=bluetooth&labelColor=ffffff&color=informational&label=Tag&logoColor=blue

# fw-AW33N_BT_SDK  [![tag][tag_badgen]][tag download]

<div align="center">
**Jieli AW33N Series General Bluetooth SDK Firmware Package**

[中文](./README.md) · [Documentation Center](https://doc.zh-jieli.com/AW33/zh-cn/master/index.html) · [SDK Version History](https://doc.zh-jieli.com/AW33/zh-cn/master/other/version/index.html) · [Report Issues](https://gitee.com/Jieli-Tech/fw-AW33N_BLE_SDK/issues)

</div>

---

## 📋 Table of Contents

- [1. Overview](#1-overview)
- [2. Supported Chips & Platforms](#2-supported-chips--platforms)
- [3. Environment Setup](#3-environment-setup)
- [4. Quick Start](#4-quick-start)
- [5. Project Structure](#5-project-structure)
- [6. Application Selection Guide](#6-application-selection-guide)
- [7. Build Guide](#7-build-guide)
- [8. Flashing & Upgrading](#8-flashing--upgrading)
- [9. Configuration](#9-configuration)
- [10. FAQ](#10-faq)
- [11. Community & Support](#11-community--support)
- [12. Certifications](#12-certifications)
- [13. Disclaimer](#13-disclaimer)

---

## 1. Overview

`fw-AW33N_BLE_SDK` is a general Bluetooth SDK firmware development kit developed by Jieli Technology for AW33N series chips. Based on bare-metal system, this SDK integrates a complete BLE protocol stack and abundant application demos, supporting the following scenarios：

| Application Type | Typical Products |
|---------|---------|
| BLE Transparent / Data Transmission | Transparent transmission, data communication, device scanning, broadcast beacons, adapters, AT command modules, locators (Find My & Find Hub), etc. |
| HID Human-Computer Interaction | Media playback control, remote controllers, selfie triggers, page turners, 3-mode mice (supports up to 1kHz report rate over 2.4G/USB), etc. |

This repository stores the official Release source code and demo projects of the SDK. Compilation requires matching library files (`lib.a`) and sub-repositories following specified naming rules.

---

## 2. Supported Chips & Platforms

### 2.1 Chip Series

| Chip Platform | Chip Models                                | Applicable Applications |
| ------------- | ------------------------------------------ | ----------------------- |
| **bd57**      | AW332B / AW333A / AW334A / AW338A / AW338B | transfer / hid          |

### 2.2 Supported Bluetooth Specifications

| Bluetooth Standard | QDID                                                         | Status      |
| ------------------ | ------------------------------------------------------------ | ----------- |
| Core v5.4          | [DN:Q332415](https://qualification.bluetooth.com/ListingDetails/260833) | ✅ Certified |

---

## 3. Environment Setup

### 3.1 Prerequisites

| Operating System | Description                                       |
| ---------------- | ------------------------------------------------- |
| **Windows**      | ✅ Code::Blocks IDE is recommended for compilation |
| **Linux**        | ✅ Supports Makefile command-line compilation      |

### 3.2 Install Compilation Toolchain

1. Download and install the **Jieli Official Compilation Toolchain**: [Download Link](https://doc.zh-jieli.com/Tools/zh-cn/dev_tools/dev_env/index.html)

2. Linux users can download from: 

   pkgman.jieliapp.com

   - Extract the archive to `/opt/jieli`
   - Confirm the file `/opt/jieli/common/bin/clang` exists

3. After installation, open terminal / command prompt for verification:

```bash
# Verify toolchain installation
clang --version
```

### 3.3 Install Flashing Tools

| Tool Name                  | Purpose                                                 | Access Method                                                |
| -------------------------- | ------------------------------------------------------- | ------------------------------------------------------------ |
| **USB Upgrade Tool**       | Flash firmware onto target hardware boards              | [Application Link](https://item.taobao.com/item.htm?id=620295020803) · [User Guide](https://doc.zh-jieli.com/Tools/zh-cn/dev_tools/forced_upgrade/index.html) |
| **Mass Production Burner** | Mass production / bare die programming                  | [User Guide](https://doc.zh-jieli.com/Tools/zh-cn/mass_prod_tools/burner_1tuo2/index.html) |
| **Wireless Test Box**      | OTA upgrade / RF calibration / finished product testing | [Application Link](https://item.taobao.com/item.htm?id=620942507511) · [User Guide](https://doc.zh-jieli.com/Tools/zh-cn/mass_prod_tools/testbox_1tuo2/index.html) |

---

## 4. Quick Start

### 4.1 Clone Repository

```bash
git clone https://github.com/Jieli-Tech/fw-AW33N_BLE_SDK.git
或者
git clone https://gitee.com/Jieli-Tech/fw-AW33N_BLE_SDK.git

cd fw-AW33N_BLE_SDK
```

### 4.2 Select Target Project

Choose the corresponding demo project based on your product requirements:

```
SDK Root Directory
├── apps/demo/transfer    # BLE transparent transmission & data transmission applications
└── apps/demo/hid/        # HID human-computer interaction device applications
```

### 4.3 Select Chip Model & Board Configuration

Each application folder contains a `board/` subdirectory categorized by chip platforms:：

```
apps/demo/hid/board/
├── bd57/   # AW33N series (3 product projects + 1 demo board configuration)
```

Files contained in each chip directory:

- `Makefile` - Compilation script
- `board_*.cbp` - Code::Blocks project file
- `board_xxx.c` - Board initialization source code
- `board_xxx_cfg.h` - Board-level hardware configuration (GPIO pins, peripherals, etc.)
- `board_xxx_global_build_cfg.h` - Global build configuration (feature switches)

### 4.4 Compile & Flash Firmware

**Method 1: Code::Blocks (Recommended for Windows)**

```bash
# 1. Navigate to target board directory
cd apps/demo/hid/board/bd57/

# 2. Double-click to open .cbp project file (e.g. AW33N_hid.cbp)
# 3. In Code::Blocks, click Build → Build (Shortcut: Ctrl+F9)
# 4. After successful compilation, flash generated .hex file via USB Upgrade Tool
```

**Method 2: Makefile Command Line**

```bash
# For Windows users
Double-click tools/make_prompt.bat to launch pre-configured command line

# For Linux/macOS users
cd SDK root directory

# Compile full project
make aw33n_hid

# After compilation, locate .hex firmware in corresponding board folder
```

> **💡 Tip**: All supported compilation targets are listed in comments at the top of [Makefile](https://gitee.com/Jieli-Tech/fw-AW33N_BLE_SDK/blob/master/Makefile).

**Method 3: VS Code Compilation**

VS Code build tasks are pre-configured in the repository. Press `Ctrl+Shift+B` to select compilation target.

---

## 5. Project Structure

```
fw-AW33N_BLE_SDK/
├── apps
│   ├── app/                # Application layer source code
│   │   ├── bsp/                  # Common modules, SDK global config & output directory
│   │   │   ├── common/             # Cross-project shared modules
│	│   │   │   ├── bt_common/             # General Bluetooth processing logic
│	│   │   │   ├── codeswitch/            # Rotary encoder driver
│	│   │   │   ├── common_uart/           # Universal UART adapter driver
│	│   │   │   ├── ir/                    # IR remote driver
│	│   │   │   ├── key/                   # Key input driver
│	│   │   │   ├── mouse_sensor/          # Motion sensor driver
│	│	│	│	├── .../
│	│   │   │   ├── msg/                   # System message scheduler
│	│   │   │   ├── temp_trim /            # Chip temperature adaptive calibration
│	│   │   │   ├── third_party_profile/   # Third-party Bluetooth profile processing
│	│   │   │   ├── update/                # Firmware upgrade logic
│	│   │   │   ├── usb/                   # USB driver
│	│   │   │   ├── vm/                    # System event management
│	│	│	│	├── .../
│	│   │   │   └── my_malloc.c/           # System heap memory management
│	│	│	├── cpu                   # CPU core & low-level system processing files
│	│	│	├── .../          
│	│	│	└── start                 # Power-up application entry function
│   │   └── postbuild/            # Pre-build config & flashing script directory
│   │   │   └── bd57/                  # Static library lib.a + tool scripts for each chip platform
│   │── demo/
│   │   ├── hid/                       # 📌 HID Applications (Keyboard/Mouse/Remote Controller/Gamepad)
│   │   └── tranfer/                   # 📌 BLE Data Transmission Applications
│   └── include_lib/                # Global header files (BT stack, peripheral drivers, media, system, CPU, etc.)
│       ├── bt_controller_include /    # Bluetooth controller low-level headers
│       ├── bt_include /               # Bluetooth upper-layer protocol stack headers
│       ├── device  /                  # Peripheral driver headers
│       ├── fs  /                      # File system headers
│       ├── msg   /                    # System message queue headers
│       ├── update  /                  # Wireless OTA upgrade headers
│       ├── common /                   # General utility headers
│       ├── cpu/                       # Chip platform dedicated headers
│       ├── .../
│       └── flash/                 # Precompiled static library lib.a files for each chip platform
├── doc/                    # SDK documentation resources: release notes, chip datasheets, hardware design docs, user manuals
├── tools/                  # Compilation utilities & automation scripts
│   └── make_prompt.bat     # Windows dedicated Make command line entry
├── Makefile                # Top-level master Makefile, unified compilation entry
├── default.workspace       # Code::Blocks workspace file
└── .vscode/                # VS Code configuration (predefined build tasks in tasks.json)
```

### 5.1 Key Directory Explanation

| Directory Path                      | Function Description                                         |
| ----------------------------------- | ------------------------------------------------------------ |
| `apps/demo/*/board/`                | **Hardware Board Configuration**: Pin mapping, peripheral initialization, global build switches |
| `apps/demo/*/examples/`             | **Reference Demo Code**: Business samples that can be copied and modified directly |
| `apps/demo/*/include/`              | **Application Headers**: Public interface definitions of each functional module |
| apps/demo/*/config/                 | **Library Feature Trimming Config**: Enable/disable built-in SDK modules to control firmware size |
| apps/demo/*/config/                 | **Common Functional Modules**: Basic functions shared across example codes |
| ` apps/include_lib/liba/bd**/flash` | **Precompiled Static Libraries**: *.a archive files (Bluetooth controller library, protocol stack library, CPU low-level library, etc.) |
| `apps/app/post_build/bd**/`         | **Flashing Toolkit**: download.bat, fw_add.exe, isd_download.exe and other flashing programs |

---

## 6. Application Selection Guide

### 6.1 TRANSFER (`apps/demo/transfer`)

| Item                     | Description                                                  |
| ------------------------ | ------------------------------------------------------------ |
| **Applicable Scenarios** | Transparent transmission, data communication, device scanning, broadcast beacons, adapters, AT command modules, locators (Find My & Find Hub) |
| **Key Features**         | Data transparent transmission, AT command control, integration with third-party tracking tags |
| **Reference Doc**        | [TRANSFER Development Manual](https://doc.zh-jieli.com/AW33/zh-cn/master/module_demo/spple/index.html) |

### 6.2 HID (`apps/demo/hid`)

| Item                     | Description                                                  |
| ------------------------ | ------------------------------------------------------------ |
| **Applicable Scenarios** | Media playback control, remote controllers, selfie triggers, page turners, 3-mode mice (supports up to 1kHz report rate over 2.4G/USB) |
| **Key Features**         | Generic HID support, triple-mode mouse, high report rate     |
| **Reference Doc**        | [HID Development Manual](https://doc.zh-jieli.com/AW33/zh-cn/master/module_demo/hid/index.html) |



---

## 7. Compilation Guide

### 7.1 Quick Compilation Command Table

All commands shall be executed under SDK root directory:

| Target Product                | Chip Platform | Application Type | Compilation Command    |
| ----------------------------- | ------------- | ---------------- | ---------------------- |
| AW33N                         | bd57          | Transfer App     | `make aw33n_transfer ` |
| AW33N                         | bd57          | HID App          | `make aw33n_hid`       |
| **Compile All Projects**      | All Platforms | All Apps         | `make all`             |
| **Clean All Build Artifacts** | All Platforms | All Apps         | `make clean`           |

### 7.2 Clean Compilation Files of Single Project

```bash
make clean_aw33n_transfer    # Delete intermediate files generated by aw33n_transfer project
make clean_aw33n_hid         # Delete intermediate files generated by aw33n_hid project
```

### 7.3 Notes for Linux Compilation

```bash
# 1. Raise system file descriptor limit (linking requires loading massive source files)
ulimit -n 8096

# 2. Enter SDK root directory and run multi-thread compilation
make aw33n_transfer -j`nproc`
```

### 7.4 Common Compilation Errors & Solutions

| Error Message                | Solution                                                     |
| ---------------------------- | ------------------------------------------------------------ |
| `clang: command not found`   | Jieli compilation toolchain not installed, or system environment variables missing |
| `Too many open files`        | Run `ulimit -n 8096` in Linux terminal to increase file handle limit |
| `cannot find -lxxx`          | Corresponding static library .a missing, check path `apps/include_lib/liba/*/flash` |
| `undefined reference to ...` | Target module disabled in feature trimming config, check corresponding `lib_*_config.c` |

---

## 8. Flashing & Firmware Upgrade

### 8.1 First-Time Full Board Flashing Process

1. **Hardware Connection**: Connect development board to PC via USB or UART cable
2. **Enter Flashing Mode**: Hold the flash button on the board, then power cycle or reset the device
3. **Launch Flashing Software**: Run `isd_download.exe` USB Upgrade Tool
4. **Select Firmware**: Choose compiled `.hex` firmware file
5. **Start Download**: Click download button and wait for flashing completion

> **⚠️ Notice**: Confirm stable USB connection and target board enters flashing mode before programming.
>
> Detailed explanation of INI config file (apps/app/post_build/bd**/flash/isd_config_ini.c): [Download Script Configuration Guide](https://doc.zh-jieli.com/Tools/zh-cn/mass_prod_tools/common_function/index.html)

### 8.2 OTA Over-the-Air Upgrade

This SDK supports single-bank and dual-bank Bluetooth OTA upgrade schemes. Full tutorial: [OTA Upgrade Development Document](https://doc.zh-jieli.com/AW33/zh-cn/master/update/update_main.html)

---

## 9. Configuration Instructions

### 9.1 SDK Feature Trimming Configuration

Under `config/` folder of each application project, modify below files to cut SDK functions as needed and reduce firmware size:

```bash
apps/demo/hid/config/
├── lib_btctrler_config.c    # Bluetooth controller low-level configuration
├── lib_btstack_config.c     # Bluetooth protocol stack feature configuration
├── lib_driver_config.c      # Peripheral driver module switch config
├── lib_profile_config.c     # Bluetooth Profile protocol configuration
├── lib_system_config.c      # System core function configuration
├── lib_update_config.c      # OTA upgrade module configuration
└── log_config.c             # UART log output level & channel configuration
```

### 9.2 Hardware Board Configuration Explanation

`board_xxx_cfg.h` under each hardware directory contains:

- **Pin Assignment**: Definition of UART/SPI/I2C/GPIO and other peripheral pins
- **Peripheral Switches**: Enable or disable individual hardware peripheral modules
- **Clock Parameters**: CPU main frequency, peripheral clock source configuration

`board_xxx_global_build_cfg.h` contains:

- **Global Feature Switches**: Unified enable/disable of complete functional modules
- **Memory Parameters**: Stack size, data buffer pool capacity configuration

------

## 10. Frequently Asked Questions

### 10.1 Development Workflow Related

**Q: How to create a custom project?**

A: Copy existing board configuration folder under the same chip platform, then modify pin and peripheral parameters in `board_xxx_cfg.h`.

**Q: How to add support for a new chip model?**

A: Create platform folder under `cpu/` with matching liba static libraries and flashing tools; then add corresponding hardware configuration directory under `apps/demo/*/board/`.

### 10.2 Compilation Related

**Q: Windows prompts 'make' is not an internal or external command?**

A: Run script `tools/make_prompt.bat`, it will auto-load all environment variables and Make executable path.

**Q: How to speed up compilation?**

A: Add `-j` parameter to enable multi-thread compilation, example: `make aw33n_transfer -j4`.

### 10.3 Debugging Tips

- **UART Log Debugging**: Modify `log_config.c` to adjust log output level and print port
- **GPIO Hardware Debugging**: Use spare GPIO to output level waveforms for timing measurement
- **More Issues Check**: Visit [Gitee Issue Board](https://gitee.com/Jieli-Tech/fw-AW33N_BLE_SDK/issues)

------

## 11. Community & Technical Support

### Technical Communication Channels

| Platform             | Group ID / Link | Status                 |
| -------------------- | --------------- | ---------------------- |
| **DingTalk Group 1** | `90400000565`   | ✅ Open for new members |

### Supporting Resource Links

| Resource Type                          | Access URL                                                   |
| -------------------------------------- | ------------------------------------------------------------ |
| 📖 Official Online Documentation Center | [doc.zh-jieli.com/AW33](https://doc.zh-jieli.com/AW33/zh-cn/master/index.html) |
| 📄 Chip Datasheet                       | [Brief Chip Manual](https://doc.zh-jieli.com/vue/#/docs/aw33n) / [Local Document](chrome://doubao-chat/chat/doc) |
| 📚 SDK Version Changelog                | [Release Log](https://doc.zh-jieli.com/AW33/zh-cn/master/other/version/index.html) |
| 🏗️ SDK Overall Architecture Doc         | [Module Architecture Guide](https://doc.zh-jieli.com/AW33/zh-cn/master/getting_started/sdk_app_develop/index.html) |
| 🛒 Devkit Purchase Channel              | [Jieli Official Taobao Store](https://shop321455197.taobao.com/) |
| 🐛 Bug Report & Feature Request         | [Gitee Issues](https://gitee.com/Jieli-Tech/fw-AW33N_BLE_SDK/issues) |

---

## 12. Certification Information

The Bluetooth protocol stack built into this SDK has obtained official Bluetooth SIG certification:

| Bluetooth Standard Version | QDID Number | Certification Detail Link                                    |
| -------------------------- | ----------- | ------------------------------------------------------------ |
| Core v6.0                  | DN:Q332415  | [View Full Certification Information](https://qualification.bluetooth.com/ListingDetails/260833) |

---

------

## 13. Disclaimer

`fw-AW33N_BLE_SDK` is designed for development based on AW33N series chips. AW33N chips support mainstream general Bluetooth product solutions, applicable to R&D evaluation, sample prototyping, small-batch and mass production. Official SDK release versions can be viewed on repository [Tags Page](https://github.com/Jieli-Tech/fw-AW33N_BLE_SDK/tags) and [Releases Page](https://gitee.com/Jieli-Tech/fw-AW33N_BLE_SDK/tags).

---

<div align="center">
  <sub>Copyright © 2024-2026 Zhuhai Jieli Technology Co., Ltd. All rights reserved.</sub>
</div>