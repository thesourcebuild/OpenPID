# How to Build

## Table of Contents

- [Compile-time tuning](#compile-time-tuning-open_pidh)
- [Build variables](#build-variables)
- [Build from Packages](#build-from-packages)
- [Build using Build-Helpers scripts](#build-using-build-helpers-scripts)

## Compile-time tuning (`open_pid.h`)

All `PID_*` constants in [`src/open_pid.h`](../src/open_pid.h) use `#ifndef`
guards, so any build system can override them via `-D` flags. The default
anti-windup mode is clamp.

See [`src/open_pid.h`](../src/open_pid.h) for the complete list of tunables and
exported APIs.

For shared-library builds, define `OPENPID_SHARED` and `BUILD_LIB_SHARED` when
compiling the library itself.

## Build variables

| Variable | Default | Description |
|---|---|---|
| `PID_USE_DOUBLE=0\|1` | 0 | Use `double` instead of `float` for all PID math |
| `PID_ANTIWINDUP_METHOD=0\|1` | 0 | Select clamp or back-calculation anti-windup |
| `OPENPID_SHARED=0\|1` | 0 | Enable shared-library symbol exports/imports |
| `BUILD_LIB_SHARED=0\|1` | 1 | Build the shared library |
| `OPENPID_BUILD_TESTS=ON\|OFF` | ON | Build unit tests (CMake) |
| `OPENPID_BUILD_EXAMPLES=ON\|OFF` | ON | Build example programs (CMake) |
| `build_tests=true\|false` | true | Build unit tests (Meson) |

Passing the build options explicitly keeps the chosen toolchain on the
requested path.

## Build from Packages

Pre-built packages are available as release artifacts. Each package ships the
library sources, headers, build files, and reference examples ready to build.

### Option 1: Source Drop-in Package

Download a `OpenPID-<version>-src` package from Releases.

Copy `src/` into your project and include the source files in your build:

- Add `src/open_pid.c` to your compile targets.
- Add `src/` to your include path.
- Use `src/open_pid.h` as the public header, and `PID_ANTIWINDUP_METHOD` to
  select the anti-windup mode at compile time.

---

### Option 2: CMake Package (recommended CMake 3.14)

Download a `OpenPID-<version>-cmake` package from Releases.

Specify the package location and build:

```bash
# Using CMAKE_PREFIX_PATH
cmake -B build -DCMAKE_PREFIX_PATH=/path/to/OpenPID-<version>-cmake
cmake --build build
```

Or set `OpenPID_DIR` to point at the package directly:

```bash
cmake -B build -DOpenPID_DIR=/path/to/OpenPID-<version>-cmake/lib/cmake/OpenPID
cmake --build build
```

#### Use in your project

```cmake
find_package(OpenPID REQUIRED)

add_executable(my_app main.c)
target_link_libraries(my_app PRIVATE OpenPID::OpenPID)
```

The `OpenPID::OpenPID` target carries the required shared-library linkage.

#### Build the included examples

```bash
cd OpenPID-<version>-cmake
cmake -S examples-gnuplot -B examples-gnuplot/build -DCMAKE_PREFIX_PATH=.
cmake --build examples-gnuplot/build
```

Run the examples:

```bash
# Linux / macOS
./examples-gnuplot/build/basic

./examples-gnuplot/build/rc
# Windows (PowerShell)
.\examples-gnuplot\build\windows\binaries\basic.exe
.\examples-gnuplot\build\windows\binaries\rc.exe
```

#### Custom configuration

Override compile-time limits at the consumer side:

```cmake
target_compile_definitions(OpenPID PRIVATE
    PID_ANTIWINDUP_METHOD=PID_ANTIWINDUP_BACK_CALCULATION
)
```

Or provide a user-defined build definition set at any path:

```cmake
target_compile_definitions(OpenPID PRIVATE
    OPENPID_SHARED=1
    BUILD_LIB_SHARED=1
)
```

When `OPENPID_SHARED=1` is defined, the library exports symbols on Windows
and Cygwin, and on GCC uses default visibility.

---

### Option 3: Meson Subproject Package

Download a `OpenPID-<version>-meson` package from Releases.

#### Direct build (library + optional examples)

```bash
cd OpenPID-<version>-meson
meson setup build -Dbuild_examples=true -Dbuild_tests=true
meson compile -C build
```

Run the examples:

```bash
# Linux / macOS
./build/basic
./build/rc

# Windows (Command Prompt, PowerShell)
.\build\basic.exe
.\build\rc.exe
```

Omit `-Dbuild_examples=true` to build the library only.

#### Use as a subproject in your project

Copy the package into `subprojects/`:

```bash
cp -r OpenPID-<version>-meson /path/to/your-project/subprojects/OpenPID
```

Or use a `.wrap` file (included in the release):

```ini
# subprojects/OpenPID.wrap
[wrap-file]
directory = OpenPID-<version>-meson
source_filename = OpenPID-<version>-meson.tar.gz
source_url = https://github.com/.../releases/...
```

Then in your `meson.build`:

```meson
project('my_project', 'c')

openpid_dep = dependency('OpenPID')

executable('my_app', 'main.c',
    dependencies: [openpid_dep],
)
```

---

## Build using Build-Helpers scripts

The `scripts/build-helpers/` directory contains build wrappers for all
supported toolchains. Each builder supports common targets (`all`, `lib`,
`shared`, `tests`, `run-tests`, `examples`, `clean`, `clean-all`) and passes
toolchain-specific build options through.

### Windows (native) MSVC or MinGW

```cmd
:: Auto-detect MSVC first, then MinGW, then CMake, then Meson
scripts\build-helpers\build.bat                                  (all targets)
scripts\build-helpers\build.bat msvc                             (force MSVC)
scripts\build-helpers\build.bat gcc                              (force MinGW GCC)
scripts\build-helpers\build.bat cmake                            (CMake)
scripts\build-helpers\build.bat meson                            (Meson)
```

Pass build variables and targets after the toolchain name:

```cmd
scripts\build-helpers\build.bat gcc examples
scripts\build-helpers\build.bat msvc run-tests
scripts\build-helpers\build.bat cmake -DOPENPID_BUILD_EXAMPLES=OFF
scripts\build-helpers\build.bat meson -Dbuild_examples=false
```

Thin `.bat` `.ps1` wrappers are also available for direct invocation:

```cmd
scripts\build-helpers\build_mingw_gcc BUILD_LIB_SHARED=1
scripts\build-helpers\build_cmake -G Ninja
scripts\build-helpers\build_meson build\meson\windows
scripts\build-helpers\build_msvc
```

### Windows (WSL cross-compile) Linux GCC toolchain via WSL

Cross-compile the Linux build from Windows using WSL:

```cmd
scripts\build-helpers\build_wsl                               (gcc, default)
scripts\build-helpers\build_wsl run-tests                     (gcc, tests)
scripts\build-helpers\build_wsl shared                        (gcc, shared library)
scripts\build-helpers\build_wsl clean-all                     (gcc, clean)
scripts\build-helpers\build_wsl -Backend cmake                (cmake)
scripts\build-helpers\build_wsl -Backend meson                (meson)
scripts\build-helpers\build_wsl -WslDist Ubuntu-24.04 clean   (custom distro)
```

Build arguments are forwarded to the selected backend.

### Linux / macOS (native)

Use the shell scripts directly:

```bash
./scripts/build-helpers/build_mingw_gcc.sh                    # gcc, default
./scripts/build-helpers/build_mingw_gcc.sh run-tests          # gcc, tests
./scripts/build-helpers/build_mingw_gcc.sh shared             # gcc, shared library
./scripts/build-helpers/build_cmake.sh                        # cmake
./scripts/build-helpers/build_meson.sh                        # meson

# With build variables
./scripts/build-helpers/build_mingw_gcc.sh tests
```

### Output directories

| Platform | Backend | Output |
|---|---|---|
| Windows | MSVC | `build\msvc\windows\{binaries,tests,libs,obj}\` |
| Windows | MinGW GCC | `build\gcc\windows\{binaries,tests,libs,obj}\` |
| Windows | CMake | `build\cmake\windows\{binaries,tests,libs}\` |
| Windows | Meson | `build\meson\windows\{binaries,tests,libs}\` |
| Linux | GCC | `build/gcc/linux/{binaries,tests,libs,obj}/` |
| Linux | CMake | `build/cmake/linux/{binaries,tests,libs}/` |
| Linux | Meson | `build/meson/linux/{binaries,tests,libs}/` |
| macOS | GCC | `build/gcc/macos/{binaries,tests,libs,obj}/` |
| macOS | CMake | `build/cmake/macos/{binaries,tests,libs}/` |
| macOS | Meson | `build/meson/macos/{binaries,tests,libs}/` |

---
