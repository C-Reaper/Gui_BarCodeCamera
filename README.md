# Project README

## Overview
- This project captures camera frames and scans the configured 64-bit barcode payloads defined in `src/BarCodeCodes.h`. No OpenCV dependency is used.

## Features
- Real-time video capture
- Whole-image, multi-row barcode scanning with compact framing, duplicated length and CRC fields, and configured-code matching
- Row-adaptive thresholding of the maximum RGB channel to separate black bars from vivid backgrounds
- Automatic per-frame scanning with an on-screen status, detected code ID, and hexadecimal value
- Cross-platform build support (Linux, Windows, Wine, Web)

## Project Structure
### Prerequisites
- C/C++ Compiler and Debugger (GCC, Clang)
- Make utility
- Standard development tools
- Libraries needed in specific projects:
  - X11 for GUI display

## Build & Run
### Linux Build Process
```bash
cd /home/code/Gui_BarCodeCamera/
make -f Makefile.linux all
./build/Main
```

### Windows Build Process
```bash
cd C:\path\to\Gui_BarCodeCamera\
make -f Makefile.windows all
.\build\Main.exe
```

### Wine Build Process
```bash
cd /home/code/Gui_BarCodeCamera/
make -f Makefile.wine all
wine build/Main.exe
```

### WebAssembly Build Process
```bash
cd /home/code/Gui_BarCodeCamera/
make -f Makefile.web all
emrun --no_browser --port 8080 build/index.html
```

# Project Organization
- **build/**: .exe files produced by Main.c
- **src/**: 
  - `Main.c`: Entry point
  - `*.h`: Standalone header-based C-files, without *.c files that implement them
- **Makefile.linux**: Linux build configuration
- **Makefile.windows**: Windows build configuration
- **Makefile.wine**: Wine build configuration
- **Makefile.web**: Emscripten build configuration
- **README.md**: This file

## Barcode format and test images
The compact framing format uses an alternating pilot, sync marker, two copies of the byte length, the payload once, two copies of its CRC-32, and an end marker. The scanner can process payload lengths from 1 to 65,535 bytes (any multiple of 8 bits), samples multiple image rows, and matches CRCs against the configured codebook so payload sampling errors can be recovered when a checksum copy remains intact. Unregistered payloads are rejected. An 8-byte payload occupies 224 modules; the sample images use 4 pixels per module. Barcodes generated with the previous framed format are not compatible.

For variable-sized payloads, create a selection with its byte length, add the payload bytes, and use the dynamic scanner API:
```c
BarCode_Selection selection = BarCode_Selection_New(sizeof(payload));
BarCode_Selection_Add(&selection,payload,sizeof(payload));
BarCode_Data found = BarCode_Scan_Data(&selection,&sprite);
```

`data/BarCode_Code00.png` through `data/BarCode_Code09.png` represent the ten configured 64-bit codes from `src/BarCodeCodes.h`. `data/BarCode_Unknown00.png` through `data/BarCode_Unknown02.png` are valid compact frames using the same 8-byte payload length, but their values are deliberately absent from the configured codebook. All 13 images have colored patterned backgrounds and are suitable for camera scanning.

Run the formatted decoder regression suite from the project directory:
```bash
make -f Makefile.linux test
```
