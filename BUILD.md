# Building Diablo: The Horror on Windows 11

## Prerequisites

Install **Visual Studio** or **Visual Studio Build Tools** (2019, 2022 or 2026) with:

| Component | Where to find it |
|---|---|
| Desktop development with C++ workload | Workloads tab |
| MSVC Build Tools for x64/x86 | Included automatically |
| Windows 10 or 11 SDK (any recent version) | Optional → Desktop development with C++ |

`build-horror.ps1` picks the toolset of the installed version (v142, v143 or v145). No CMake or vcpkg is needed.

---

## Steps

### 1. Run InitProject.bat

From the repo root in a terminal:

```
InitProject.bat
```

This copies `tools\personal.props` to `personal.props` and `tools\thehorror.vcxproj.user` next to the project (your
local settings, ignored by git) if they do not exist yet.

### 2. Edit personal.props

Open `personal.props` and set:

```xml
<GameFolder>$(MSBuildProjectDirectory)\build\</GameFolder>
<FxCopDir>C:\Program Files (x86)\Windows Kits\10\bin\10.0.26100.0\x86</FxCopDir>
```

- **GameFolder** — where the built `DH.exe` will be placed. Must end with a backslash `\`. `$(MSBuildProjectDirectory)\build\` outputs into a `build/` folder at the repo root (ignored by git).
- **FxCopDir** — directory containing `fxc.exe` (the HLSL shader compiler). Use the version folder of the Windows SDK you installed (look under `C:\Program Files (x86)\Windows Kits\10\bin\`).

### 3. Build

```
.\build-horror.ps1            # Release
.\build-horror.ps1 Debug      # Debug
```

---

## After Building

The build puts `DH.exe`, `SmackW32.DLL`, `Strm2.dll` and `Standard.sn2` into your `GameFolder`. To run it, add:

```
DIABDAT.MPQ     from Diablo (required)
DHdata.mor      the data file of The Hell 4 v0.774 (TH4data.mor) under this new name (required)
config.ini      package\config.ini, the settings the mod is played with
```

## Making the release zip

```
.\make-release.ps1
```

It takes `DH.exe` from `build\` (or `-Exe <path>`) and writes `dist\DiabloTheHorror-1.0.zip`.

---

## Troubleshooting

| Error | Fix |
|---|---|
| `Cannot find fxc.exe` | Check `FxCopDir` in `personal.props` points to a folder that contains `fxc.exe` |
| `personal.props not found` | Run `InitProject.bat` first |
| `GameFolder` errors | Make sure the path ends with a backslash `\` and the folder exists |
| `v145 toolset not found` | Build with `.\build-horror.ps1`, which picks the installed toolset |
| `RC2135: file not found: ../res/credits.txt` | The v0.774 release omitted `res/credits.txt` and `res/support.txt`; this fork restores them from v0.208 |
