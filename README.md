# MiniPaint - Real-Time Raster Graphics Editor

[![C++](https://img.shields.io/badge/C++-17-blue?style=flat-square&logo=cplusplus)](https://isocpp.org/)
[![SDL2](https://img.shields.io/badge/SDL2-2.x-orange?style=flat-square)](https://www.libsdl.org/)
[![Windows](https://img.shields.io/badge/Windows-10/11-0078D6?style=flat-square&logo=windows)](https://www.microsoft.com/windows)
[![MinGW](https://img.shields.io/badge/MinGW-w64-yellow?style=flat-square)](https://www.mingw-w64.org/)

**[A lightweight C++ painting application built from scratch, demonstrating fundamental computer graphics algorithms]**

---

## 📋 About the Project

**MiniPaint** is a desktop drawing application written in **C++17** with **SDL2** used only as a thin windowing/blitting layer — every pixel that reaches the screen goes through algorithms implemented by hand. The program manipulates a software framebuffer and showcases classic raster graphics techniques (line and circle rasterization, flood fill, polygonal fill) alongside more modern stroke synthesis (Catmull-Rom splines with velocity-driven variable width, in the style of Apple Notes and Samsung Notes).

The project is structured to be educational without sacrificing usability: it ships with a Photoshop-style **HSV color picker**, **undo/redo history**, **PNG import/export**, **drag-and-drop**, and a clean modular codebase split across well-defined translation units.

---

## ✨ Features

### Drawing Tools (9)
| Tool | Description |
|------|-------------|
| **Pencil** | Free-hand stroke with smoothing, tapered ends, and pressure simulation via cursor velocity |
| **Hollow Rectangle** | Axis-aligned rectangle outline |
| **Filled Rectangle** | Solid-color rectangle |
| **Hollow Circle** | Circle outline based on radius from click |
| **Filled Circle** | Solid disc |
| **Line** | Straight line between two points, with thickness |
| **Eraser** | Free-hand stroke painting in the background color |
| **Flood Fill** | 4-connected region fill of the clicked color |
| **Eyedropper** | Picks any pixel color from the canvas |

### Color Management
* **Photoshop-style color picker**: saturation/value square + hue bar, with live SV gradient cache and live RGB readout bars.
* **8-slot fixed palette** for quick access to primary colors.
* **8-slot recent-colors history**, updated automatically after every committed edit.
* **HSV ↔ RGB conversion** for two-way color manipulation.

### Workflow
* **Variable thickness** (3 presets: 1 / 5 / 9 px), affecting all stroke-based tools.
* **Shift constraint**: while drawing a line, snaps direction to multiples of 45°; for rectangles and circles, forces a perfect square.
* **Undo / Redo** with up to 15 history levels.
* **Open** any PNG/JPG/BMP/GIF/TGA via native file dialog, `Ctrl+O`, or drag-and-drop.
* **Save** the current canvas as a compressed PNG (`sketch.png`).

---

## 🧮 Algorithms

MiniPaint implements the following computer graphics algorithms from scratch:

| Algorithm | Where | Purpose |
|-----------|-------|---------|
| **Bresenham's Line Algorithm** | `library.cpp::draw_line_bresenham` | Integer-only line rasterization with optional thickness via circle stamping |
| **Midpoint Circle Algorithm** | `library.cpp::draw_circle_hollow/filled` | 8-octant circle drawing using the decision-variable approach |
| **Scanline Polygon Fill** | `library.cpp::draw_rect_filled` | Horizontal-line filling for rectangles |
| **Flood Fill (4-Connected BFS)** | `library.cpp::flood_fill_4` | Queue-based region fill matching a target color |
| **Centripetal-style Catmull-Rom Splines** | `canvas.cpp::catmull_rom_sample` | Smooth curve interpolation through buffered cursor points; eliminates the polyline jagged look |
| **Velocity-driven Stroke Width** | `canvas.cpp::SmoothStroke::add_point` | Inverse-velocity mapping with exponential smoothing simulates pen pressure |
| **Tapered Stroke Endpoints** | `canvas.cpp::SmoothStroke::start/finish` | Stroke widths attenuated at start and end for a natural pen-lift effect |
| **HSV ↔ RGB Color Space Conversion** | `ui.cpp::rgb_to_hsv / hsv_to_rgb` | Standard hexagonal-sector formulation for the color picker |
| **Bilinear Image Sampling** | `canvas.cpp::load_canvas` | High-quality resampling when fitting an external image onto the canvas |
| **PNG Encoding/Decoding** | `vendor/stb_image_write.h` & `stb_image.h` | Single-header decoders/encoders for image I/O |

Rendering itself is fully software-based: every primitive writes into a `std::vector<RGB>` framebuffer, which is then uploaded each frame as an SDL2 streaming texture for presentation.

---

## 🚀 Installation

### Prerequisites
* **Windows 10 / 11**
* **MinGW-w64** with `g++` (tested with GCC 8.1.0)
* **SDL2** runtime — `SDL2.dll` is included in the repository root

> **Note**: The build also links against `comdlg32` for the native "Open File" dialog. This library ships with Windows and requires no separate installation.

### 1. Clone the Repository
```bash
git clone <your-repository-url>
cd minipaint
```

### 2. Verify Project Structure
The repository should already contain everything needed to build:

```text
minipaint/
├── src/                  ← Application source code
│   ├── main.cpp
│   ├── app.h / app.cpp
│   ├── events.h / events.cpp
│   ├── canvas.h / canvas.cpp
│   ├── ui.h / ui.cpp
│   ├── library.h / library.cpp
│   └── platform.h / platform.cpp
│
├── vendor/               ← Third-party single-header libraries
│   ├── stb_image.h
│   └── stb_image_write.h
│
├── include/SDL2/         ← SDL2 development headers
├── lib/                  ← SDL2 link libraries
├── images/               ← UI tool icons (PNG)
├── .vscode/              ← Editor/build configuration
└── SDL2.dll              ← SDL2 runtime DLL
```

### 3. Build
From the project root, compile all source files into a single executable:

```bash
g++ -std=c++17 src/main.cpp src/app.cpp src/events.cpp src/canvas.cpp src/library.cpp src/ui.cpp src/platform.cpp -o minipaint.exe -I./include -I./vendor -L./lib -lmingw32 -lSDL2main -lSDL2 -lcomdlg32
```

Or, if using **Visual Studio Code**, just run the predefined task **`Compile and Run Mini Paint`** (Ctrl+Shift+B).

### 4. Run
```bash
./minipaint.exe
```

The application window opens centered on screen with a fresh white canvas (800 × 600).

---

## 💻 Usage

### Mouse
| Action | Effect |
|--------|--------|
| Click on a tool icon | Select the tool |
| Click on a color swatch | Use that color from the palette |
| Click on the color preview | Open the HSV color picker |
| Drag inside the canvas | Draw with the current tool |
| Click & drag inside the picker | Adjust hue / saturation / value |
| Drag a file into the window | Load it as the canvas content |

### Keyboard Shortcuts
| Shortcut | Action |
|----------|--------|
| `B` | Pencil |
| `E` | Eraser |
| `R` / `T` | Hollow / Filled rectangle |
| `O` / `P` | Hollow / Filled circle |
| `L` | Straight line |
| `F` | Flood fill |
| `I` | Eyedropper |
| `Shift` (hold while drawing) | Constrain shape (45° line / square / perfect circle) |
| `Ctrl + S` | Save canvas as `sketch.png` |
| `Ctrl + O` | Open image file dialog |
| `Ctrl + N` | Clear canvas |
| `Ctrl + Z` | Undo |
| `Ctrl + Y` or `Ctrl + Shift + Z` | Redo |
| `Esc` | Close color picker |

### Color Picker Tips
* **SV square**: pick saturation (X) and brightness (Y) for the current hue.
* **Hue bar**: scroll the rainbow strip on the right to change hue; the SV gradient updates in real time.
* **Recent colors row** at the bottom: shows the 8 most recently used colors; clicking one restores it.
* The picker is **modal**: clicking outside it closes it (commit), or press `Esc` / click the red `✕`.

---

## 🗂️ Project Structure

```text
src/main.cpp        Entry point (15 lines)
src/app.h/.cpp      AppState struct, SDL lifecycle, per-frame render pipeline
src/events.h/.cpp   Mouse, keyboard, and drag-drop event dispatch
src/canvas.h/.cpp   Shapes, SmoothStroke, History (undo/redo), save_canvas, load_canvas
src/ui.h/.cpp       Toolbar layout, hit-testing, HSV color picker
src/library.h/.cpp  Rasterization primitives (Bresenham, circles, flood fill, blit)
src/platform.h/.cpp Win32 native "Open File" dialog
```

The architecture follows a strict dependency hierarchy:

```text
main -> app -> events -> canvas
              \     \-> ui    \-> library
               \-> canvas
```

`library.cpp` has no external project dependencies and contains only pure rasterization functions; everything else builds on top of it.

---

## 📄 License and Credits

This project was developed as a **Computer Graphics course assignment**, focused on the hands-on implementation of classic raster algorithms (Bresenham, midpoint circle, scanline fill, flood fill) plus modern stroke synthesis techniques (Catmull-Rom interpolation, velocity-driven width, tapered endpoints) that mirror those found in commercial drawing applications.

External libraries used:
* **[SDL2](https://www.libsdl.org/)** — window creation, surface management, event polling.
* **[stb_image](https://github.com/nothings/stb) / stb_image_write** — image decoding/encoding (PNG, JPG, BMP, GIF, TGA), public domain.
* **Win32 `commdlg`** — native "Open File" dialog.

Developed for technical demonstration, educational purposes, and software engineering portfolio development.
