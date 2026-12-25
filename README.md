# mad2-wasm

An unofficial static recompilation of *Madagascar: Escape 2 Africa* (`Title ID: 4156081D`) targeting **WebAssembly** (`wasm64`), **WebGPU**, and **WebAudio**, powered by [ReXGlue](https://github.com/rexglue/rexglue-sdk).

> **Disclaimer:** This is an independent, fan-made static recompilation project created for educational and preservation purposes. It is not affiliated with, endorsed by, or associated with DreamWorks Animation, Activision, or Toys for Bob. **No copyrighted game files, executables, or assets are included in this repository**—you must provide your own legally obtained copy of the game.

---

## Known Issues & Status

> [!WARNING]
> **Experimental Build:** This project is in active early development. Expect graphical glitches and occasional instability.

- **WebGPU Color / Channel Swizzle Tinting:** Because the WebGPU backend (`rexgpu-webgpu`) was adapted from **Trials HD Recomp**, certain render-target/texture channel swizzles currently cause red/green color tinting in 3D scenes.
- **2D HUD Font Prompts:** While 3D world prompts switch dynamically, inline 2D HUD/menu button glyphs (`A`, `B`, `X`, `Y`) still display standard gamepad icons.

---

## Building & Running

### Prerequisites
- **Visual Studio 2022** with the **C++ Clang tools** component (run from **x64 Native Tools Command Prompt for VS**)
- **Emscripten SDK (`emsdk`)** (with Memory64, JSPI, and `emdawnwebgpu` support)
- **CMake**, **Ninja**, and **Python 3**
- Your own legally obtained game files (`default.xex`, `global.bld`, and level archives from `Title ID: 4156081D`)

### Steps

1. **Initialize Submodule & Apply SDK Patch:**
   ```cmd
   git submodule update --init sdk
   git -C sdk -c core.symlinks=false submodule update --init --recursive
   git -C sdk apply ..\mad2.patch
   ```

2. **Place Game Files & Run Codegen:** Extract your legally obtained game files into `assets\`, then build the patched codegen tool and generate the C++ sources (also re-run this after editing `mad2_manifest.toml`):
   ```cmd
   build_codegen.bat
   ```

3. **Build WebAssembly:**
   ```cmd
   build_web.bat
   ```
   Output is written to `out\build\web-wasm64-release\web\`.

4. **Serve & Play:** Run `run_web.bat` and open the printed URL (`http://127.0.0.1`) in Chrome or Edge (WebGPU + Memory64 + JSPI required).

---

## Default Keyboard Controls

| Action | Key(s) |
| :--- | :--- |
| **Move** | `W` `A` `S` `D` |
| **Camera** | `Arrow Keys` |
| **Jump / Confirm (A)** | `Space`, `Enter`, `C` |
| **Special / Back (B)** | `F`, `Backspace` |
| **Primary Attack (X)** | `Q`, `Left Shift` |
| **Secondary Action (Y)** | `E` |
| **Shoulders (LB / RB)** | `F1` / `1`, `F2` / `3` |
| **Triggers (LT / RT)** | `Z`, `X` |
| **Pause (Start)** | `Esc` |
| **Map / Select (Back)** | `Tab` |

---

## Credits

- **[Trials HD Recomp](https://github.com/snufflyyy/trials-hd-recompiled)** — Source of the `rexgpu-webgpu` WebGPU graphics backend (`src/gpu_webgpu/`), adapted and patched for *Madagascar: Escape 2 Africa*.
- **[ReXGlue](https://github.com/rexglue/rexglue-sdk)** — Static recompilation runtime and toolkit.
- **[Xenia](https://xenia.jp)** & **[XenonRecomp](https://github.com/hedge-dev/XenonRecomp)** — Foundational GPU/CPU research and static recompilation techniques.
