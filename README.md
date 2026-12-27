# libavm-emon

[![pipeline status](https://git.avmenergo.ru/avm-energo/libavm-emon/badges/master/pipeline.svg)](https://git.avmenergo.ru/avm-energo/libavm-emon/-/pipelines)
[![latest release](https://git.avmenergo.ru/avm-energo/libavm-emon/-/badges/release.svg)](https://git.avmenergo.ru/avm-energo/libavm-emon/-/releases)

Русская версия: [README_RU.md](README_RU.md)

This software was made by AVM-Energo LLC with the help of Claude.

**libavm-emon** is a protocol library for the ЭМ‑3.1КМ ("Energomonitor") power-quality meter, for
AVM-Energo projects. It talks to the device over either RS-232 or USB (the
device's own USB port, not a generic virtual-COM assumption) and implements
`GetDeviceInfo`, `SetLimits`, `GetSupportedLimits` and `GetAnalogInputs`
(plus the historical identity API in `Calibration.h`).

A parallel Python implementation in `py/` was used to reverse-engineer and
validate the protocol against real hardware before the C++ port. The full
investigation log is in `md/mindflow.md`, the implementation plan in
`md/plan.md`, and the wire-format reference in `md/pseudocode.md`.

# Requirements

- Tools:
  - CMake 3.25+ and Ninja (preset builds)
  - Clang (Linux presets and cross-builds) or MSVC 2019 16.10+ (native Windows)
  - For MinGW cross-builds: `x86_64-w64-mingw32-gcc`, `g++` and `windres`
    (Fedora MinGW packages; Qt 6 cross environment with host tools in `/usr`,
    as in the `fedora-mingw-qt6` CI image)
  - For developer hooks: `pre-commit`, `clang-format`, `cmake-format` and
    `cmake-lint` (the latter two come from `cmakelang`)
- Dependencies:
  - Qt 6 (Core + SerialPort) — https://www.qt.io/
  - Development packages needed on consumer systems:
    `qt6-base-dev` and `qt6-serialport-dev` (DEB) or
    `qt6-qtbase-devel` and `qt6-qtserialport-devel` (RPM).

# Build and install

Preset builds from the repository root:

```bash
# Linux amd64 build check (configure + build, Ninja + Clang)
cmake --workflow --preset test

# Package workflows (build + package into build/<preset>/packages/)
cmake --workflow --preset amd64-deb
cmake --workflow --preset amd64-fc43
# Also available: arm64-deb, armhf-deb (require target-arch Qt6 sysroots)

# List all presets
cmake --list-presets=all
```

Use the build environment of the target distribution to produce correctly
tagged packages (`deb13` on Debian Trixie and `fc43` on Fedora 43). Package generators also require `dpkg-dev`/`file`/`gzip`
for DEB and `rpmbuild` for RPM.

Classic CMake build (useful for native MSVC on Windows or a specific Qt kit):

```bash
cmake -B build/local -S . -G Ninja -DBUILD_SHARED_LIBS=ON -DCMAKE_PREFIX_PATH=/path/to/qt
cmake --build build/local
cmake --install build/local --prefix /tmp/emon-install
```

Options:
- `BUILD_SHARED_LIBS` (`ON`/`OFF`): builds `libavm-emon` as shared or static.
  In top-level builds with `BUILD_SHARED_LIBS=ON`, an additional static target
  `libavm-emon-static` is built from the same sources and installed alongside
  the shared library (on MSVC its archive is named `libavm-emon-static.lib`
  and does not collide with the DLL import library).
- `CMAKE_PREFIX_PATH`: path to a Qt installation when Qt is not found
  automatically.
- `CMAKE_INSTALL_LIBDIR`: library install directory; presets set it per
  platform (`lib/x86_64-linux-gnu`, `lib/aarch64-linux-gnu`,
  `lib/arm-linux-gnueabihf`, `lib64`).
- `PROJECT_INSTALL_CMAKEDIR`: CMake package files install directory
  (default `${CMAKE_INSTALL_LIBDIR}/cmake/libavm-emon`).
- `AVM_PROJECT_VERSION` (environment variable): overrides the package version
  in a standalone top-level build (used by CI for `dev-*`/`beta-*`/`release-*`
  tags). Nested `add_subdirectory`/`FetchContent` builds keep version `2.1.0`
  from `AVM_EMON_VERSION` in `CMakeLists.txt`.

`tests/` (manual hardware tools and a Windows offline transport test) and
`examples/` are built only when this repository is the top-level project.
Nothing from `tests/` or `examples/` is installed or packaged.

# Connecting the library

Installed package (target `libavm-emon::libavm-emon`, and
`libavm-emon::libavm-emon-static` when packaged from a shared build):

```cmake
find_package(libavm-emon CONFIG REQUIRED)
target_link_libraries(my_app PRIVATE libavm-emon::libavm-emon)
```

Via `add_subdirectory()` / `FetchContent` (target name is `libavm-emon` or
`libavm-emon-static`; the former `avm-energo::libavm-emon` alias is no longer
created):

```cmake
add_subdirectory(libavm-emon)
target_link_libraries(my_app PRIVATE libavm-emon)
```

Both exported and source targets carry `Qt6::Core` and `Qt6::SerialPort` as
public link dependencies; `libavm-emonConfig.cmake` calls `find_dependency`
for them automatically.

# Usage

```cpp
#include <libavm-emon/Device.h>

// LinkType selects the serial parameters confirmed on hardware:
// RS-232: 115200 8N1; USB: 3,000,000 baud 8N2.
avm_emon::Device device("COM1", avm_emon::LinkType::Rs232);
device.connectDevice();

avm_emon::DeviceInfo info = device.getDeviceInfo();
avm_emon::AppliedLimits limits = device.setLimits(/* currentLimitType */ 0,
                                                   /* currentLimitIndex */ 3,
                                                   /* voltageLimitIndex */ 0);
avm_emon::AnalogInputs values = device.getAnalogInputs();

device.disconnectDevice();
```

Failures throw `avm_emon::ProtocolError` or `avm_emon::DeviceError` (both
derive from `avm_emon::Exception`); frame CRC is validated before a result is
returned. Complete runnable programs are in `examples/`.

## Windows USB (FTDI D2XX)

On Windows USB uses the system FTDI D2XX driver (`ftd2xx.dll`, loaded at
runtime with no link-time SDK dependency) with an 8192-byte USB IN request.
Select the EMon COM port as usual; the FTDI adapter must have a unique serial
number and a COM assignment. Close other readers first. The library checks
the opened handle against the selected COM port and reports an error if
D2XX is unavailable. RS-232 and Linux use `QSerialPort`.

A short Windows USB read permits one fresh request for Mode 3 or 15.
Mode 2 writes are never automatically repeated on this path — avoid another
retry loop in the caller. The constructor `timeoutMs` applies per read.

For a manual check with hardware, run `usb_read_test PORT METER_SERIAL` with
the built DLL on `PATH` (checks identity and supported ranges across a
reconnect, then reads 100 measurements). `usb_transport_test` exercises
framing and retry behavior offline on Windows. `manual_test` in `tests/`
supports `info`, `analog`, `limits`, `supported` and `dump` subcommands.

# Supported link types

|            | RS-232  | USB           |
|------------|---------|---------------|
| Baud rate  | 115200  | 3,000,000     |
| Framing    | 8N1     | 8N2           |
| `LinkType` | `Rs232` | `Usb`         |
