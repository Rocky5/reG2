# reG2 for the original Xbox: building

The Xbox port builds with [OXDK](https://github.com/Horrible-Dev/OXDK) (Clang and lld-link against your own XDK
libraries), [RXDK-SDL3](https://github.com/Team-Resurgent/RXDK-SDL3) for video, sound and input, a Direct3D 8
renderer, and ENet on the Xbox network stack.

## Build

Set up OXDK first (its README covers the toolchain and where the XDK libraries go). Then:

```sh
git clone https://github.com/MrMilenko/reG2.git
cd reG2
git submodule update --init port/xbox/third_party/RXDK-SDL3
make -C port/xbox -j8                  # OXDK_DIR=/path/to/OXDK if it isn't in ~/OXDK
make -C port/xbox package              # build/reG2-xbox.zip, ready to FTP
```

The XBE lands in `port/xbox/build/app_obj/default.xbe`. `XBE_LIMIT64MB=yes` builds for a stock 64 MB console.

## Layout

| Folder | What's in it |
|---|---|
| `src/` | entry point, D3D8 renderer, video, window, CRT and kernel shims, ENet on the Xbox network stack |
| `include/` | Win32 and DirectX header shims; `xbox_prelude.hpp` is included in every C++ file |
| `sdl3_oxdk/` | builds RXDK-SDL3 into `build/libSDL3.a` |
| `packaging/` | what goes in the release zip next to the XBE |
| `third_party/RXDK-SDL3` | submodule |

Xbox changes to shared code sit behind `#ifdef GTA2_XBOX`, so the other builds don't change. Right now that's the
netcode's rollback saves in `port/net`: a smaller ring of saves to fit in RAM, and SSE copies for saving and
restoring the world.

## Files on the console

The XBE's folder is `D:\`. The game data goes in `D:\data\`, and the PC paths the game asks for (`C:\Movie\...`,
`C:\GTAudio\...`) are read from there too. Settings (`gta2_registry.ini`), saves (`player\`) and `reG2.log` are written
next to the XBE. `D:\cmdline.txt`, if present, adds command line options, like `--name` for online play.

## Online

`include/reg2_version.h` and `include/reg2_commit.h` match upstream `v0.9.0` (`c075437b26`), so the Xbox passes the
public server's version check. Update both together when merging a newer upstream release.
