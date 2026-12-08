# reG2 for the Original Xbox

Xbox port of reG2, built with [OXDK](https://github.com/MrMilenko/OXDK) (Clang/LLVM + XDK 5933 libs),
[RXDK-SDL3](https://github.com/Team-Resurgent/RXDK-SDL3) for video/audio/input, a native Direct3D 8
renderer, and ENet over `xnet.lib` for online play.

## Build

```sh
git submodule update --init port/xbox/third_party/RXDK-SDL3
make -C port/xbox -j8                 # OXDK_DIR=/path/to/OXDK if not at the default
```

Output: `port/xbox/build/app_obj/default.xbe`. Set `XBE_LIMIT64MB=yes` for stock 64 MB consoles.

## Layout

- `src/`: Xbox entry point, D3D8 renderer, video, window, CRT/kernel shims, ENet on xnet.
- `include/`: Win32/DirectX header shims; `xbox_prelude.hpp` is force-included into every C++ file.
- `sdl3_oxdk/`: builds RXDK-SDL3 as `build/libSDL3.a`.
- Xbox-only changes to shared code are guarded with `#ifdef GTA2_XBOX` (e.g. the rollback ring
  size and SSE1 save/restore copies in `port/net`).

## Online

`include/reg2_version.h` and `include/reg2_commit.h` are pinned to upstream `v0.9.0` / `c075437b26`
so the build matches the public server's version check. Update them together when rebasing onto a
newer upstream release.
