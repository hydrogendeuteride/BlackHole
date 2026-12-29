# BlackHole

A Schwarzschild black hole rendered in real time with C++20 and Vulkan.

![Starlight and a glowing accretion disk bent around a black hole](screenshot.png)

## Build

The default build requires an x86-64 CPU with AVX2 and a Vulkan 1.3 GPU.

- Python 3.10+ and CMake 3.25+
- Vulkan SDK with `glslangValidator`
- [KTX-Software](https://github.com/KhronosGroup/KTX-Software/releases) headers and library

If CMake cannot find KTX, set `CMAKE_PREFIX_PATH` to its installation directory.
The optional Porsche model and Canary Wharf environment are excluded from Git.

Initialize QuaternionEngine and its dependencies before building.

```sh
git submodule update --init --recursive renderer
```

### Linux

Install Clang, Make, and the development headers for X11 or Wayland.

```sh
python3 build.py -q
./bin/blackhole
```

### Windows

Install Visual Studio Build Tools with the C++ workload and Windows SDK. Add Ninja and LLVM (`clang-cl`, `lld-link`, `llvm-rc`) to your `PATH`, then run in PowerShell.

```powershell
py .\build.py release windows -q
.\bin\blackhole.exe
```

## License

The project code is licensed under the [MIT License](LICENSE.txt). Third-party code and assets retain their own licenses.

[Third-party notices](THIRD_PARTY.txt) · [Music credits](CREDITS.txt)
