# Requirements

[Português](REQUISITOS.md) · [Back to README](README.md)

`1_preparar.ps1` checks everything in this list and offers to install what is missing. This page is for anyone who wants to know exactly what that is, or prefers to install it by hand.

## 1. The game

A copy of **Shank** for PC from Steam (about 2 GB installed). `original.json` lists the 1,271 files the build needs, with sizes and checksums, and `montar.py` checks them first.

## 2. Computer

|  | Needed | Tested on |
|---|---|---|
| System | Windows 10 or 11, 64-bit | Windows 11 Pro 22H2 (10.0.22621) |
| Processor | 64-bit x86 | AMD Ryzen 3 3200G, 4 cores |
| Memory | 8 GB suggested | 14 GB usable |
| Free disk space | 5 GB, plus the tools: about 2 GB for devkitPro | SSD |
| Internet | Only to download the tools | — |
| Permissions | Administrator rights may be requested by the devkitPro installer | — |

Measured on the test PC, building from nothing with 4 parallel steps:

- Time: **19 minutes**
- Largest size of the build folder: **1.5 GB**
- Peak memory used by the build: **2.5 GB (measured on the PSP build, which runs the same extraction steps)**

The 8 GB figure is a suggestion based on that measurement; it was not tested on a PC with 8 GB. For less memory use, lower the number of parallel steps: `.\2_montar.ps1 -Processos 2`.

## 3. General tools

| Tool | Minimum | Tested version | Installed by |
|---|---|---|---|
| [Python](https://www.python.org/) | 3.9 | 3.12.10 | winget `Python.Python.3.12` |
| [numpy](https://numpy.org/) | 1.26 | 2.5.5 | pip |
| [Pillow](https://python-pillow.org/) | 10.1 | 13.0.0 | pip |
| [Node.js](https://nodejs.org/) | — | 26.13.0 (LTS) | winget `OpenJS.NodeJS.LTS` |
| [FFmpeg (ffmpeg + ffprobe)](https://ffmpeg.org/) | — | 9.1 | winget `Gyan.FFmpeg` |
| [Microsoft Edge / Google Chrome](https://www.microsoft.com/edge) | — | Edge 159.0.4402.78 | Windows |
| [Windows PowerShell](https://learn.microsoft.com/powershell/) | — | 5.1 | Windows |

"—" means no minimum has been determined; use a current version. The browser is only used in the background, on your own PC, to draw letters and interface art.

## 4. New 3DS development kit

In the devkitPro installer, tick **3DS Development**. `1_preparar.ps1` then adds the two extra libraries. devkitPro always installs its current release; the versions below are the ones this project was tested with.

| Component | Tested version |
|---|---|
| [devkitPro installer](https://github.com/devkitPro/installer/releases/tag/v3.0.3) | 3.0.3 |
| [devkitARM](https://devkitpro.org/wiki/Getting_Started) | r68-1 (GCC 16.1.0) |
| [devkitarm-binutils](https://devkitpro.org/) | 2.46.0-1 |
| [devkitarm-newlib](https://devkitpro.org/) | 4.6.0.20260123-5 |
| [libctru](https://github.com/devkitPro/libctru) | 2.7.1-1 |
| [citro3d](https://github.com/devkitPro/citro3d) | 1.7.1-2 |
| [picasso](https://github.com/devkitPro/picasso) | 2.7.2-3 |
| [tex3ds](https://github.com/devkitPro/tex3ds) | 2.3.0-4 |
| [3dstools (3dsxtool, smdhtool)](https://github.com/devkitPro/3dstools) | 1.3.1-3 |
| [general-tools (bin2s)](https://github.com/devkitPro/general-tools) | 1.4.4-1 |
| [3ds-zlib](https://zlib.net/) | 1.3.1-1 |
| [3ds-libjpeg-turbo](https://libjpeg-turbo.org/) | 3.1.3-1 |
| [makerom](https://github.com/3DSGuy/Project_CTR/releases/tag/makerom-v0.19.0) | 0.19.0 |
| [bannertool](https://github.com/carstene1ns/3ds-bannertool/releases/tag/1.2.3) | 1.2.3 |

To install the devkitPro packages by hand, in its MSYS2 terminal:

```bash
pacman -Sy --needed 3ds-dev 3ds-zlib 3ds-libjpeg-turbo
```

### Downloads checked by the script

A file is used only if its SHA-256 matches:

| File | SHA-256 |
|---|---|
| `devkitProUpdater-3.0.3.exe` | `038a99dc84f1ca0b52e9e0e074a94a3b0672e6d7bf0988563f0ab0812dcbb38d` |
| `makerom-v0.19.0-win_x86_64.zip` | `88df4455e60556374e202d507f54ee03fac7493ec9554ab853157524b6d69db0` |
| `bannertool-1.2.3-windows.zip` | `d0f277bd875e2ad411844378155d27afe124780fcccbd81d9a594e886e2dd3c4` |

## 5. Console

|  |  |
|---|---|
| Model | New 3DS, New 3DS XL or New 2DS XL. The original 3DS is untested |
| Software | Homebrew-enabled, with the FBI title manager |
| Free space | 850 MB on the SD card while installing |
| Sound | `sdmc:/3ds/dspfirm.cdc`, created once with DSP1 |
| Tested on | New 3DS |

## 6. Check your versions

```powershell
python --version
```

```powershell
node --version
```

```powershell
ffmpeg -version
```

```powershell
C:\devkitPro\devkitARM\bin\arm-none-eabi-gcc.exe --version
```

## 7. What has not been tested

- PCs other than the one above, Windows 10, Linux and macOS
- Installing every tool from zero on a clean PC with `1_preparar.ps1`
- Versions other than the ones listed
