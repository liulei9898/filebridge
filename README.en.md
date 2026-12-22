[简体中文](README.md) | [English](README.en.md) | [日本語](README.ja.md) | [한국어](README.ko.md)

# FileBridge

[![Release](https://img.shields.io/github/v/release/liulei9898/filebridge?label=release&color=2f6feb&logo=github)](https://github.com/liulei9898/filebridge/releases/latest)
[![Downloads](https://img.shields.io/github/downloads/liulei9898/filebridge/total?color=2f6feb)](https://github.com/liulei9898/filebridge/releases)
[![Platform](https://img.shields.io/badge/platform-Windows%2010%20%7C%2011%20x64-0f7b4f)](https://github.com/liulei9898/filebridge/releases)
[![License](https://img.shields.io/badge/license-MIT-2f6feb)](LICENSE)

An SFTP file transfer tool for the Windows desktop, used to drag-and-drop upload, download and manage files between the local machine and remote servers (Linux, Windows Server, etc.). The client runs on Windows 10/11 x64; the server side only needs to provide a standard SSH/SFTP service — **both Linux (Ubuntu/CentOS/Debian) and Windows Server (OpenSSH) have been tested and verified**. Written in **C++ / Qt 5** with **libssh2** as the transport layer. Single-file portable deployment, no Python or other runtime required.

[![C++](https://img.shields.io/badge/C%2B%2B-17-00599c?logo=cplusplus&logoColor=white)](#)
[![Qt](https://img.shields.io/badge/Qt-5.15-41cd52?logo=qt&logoColor=white)](#)
[![libssh2](https://img.shields.io/badge/libssh2-SFTP-6b7c93)](#)

## Features

- **Dual-pane interface**: local directory on the left, remote directory on the right; the path bars accept direct input for quick navigation
- **Multilingual UI**: Simplified Chinese / English / Japanese / Korean; switching via the toolbar language button takes effect after an automatic restart, and you can also use the `--lang en` startup argument or follow the system language
- **Drag-and-drop transfer**: drag local files/folders onto the right pane to upload (folders are created recursively); drag remote files onto the left pane to download; you can also drag directly from Windows Explorer
- **Server-side file management**: new file, new folder, rename, cut/paste to move, recursive delete, refresh, parent directory
- **Large-file progress**: refreshed in real time in 256 KB chunks, showing the current file, transferred/total size and percentage, and can be cancelled midway
- **Resume transfer**: judged by "file size + modification time", continues automatically from the interruption point, and already completed files are skipped automatically
- **Force overwrite**: hold `Shift` while uploading/downloading to ignore resume and skip checks and always overwrite from the beginning
- **Single instance**: launching again does not open a second window but brings the existing window to the front
- **Minimize to tray**: stays in the tray after minimizing, double-click the icon to restore, and exit from the tray menu
- **Host fingerprint verification**: the server fingerprint is recorded on the first connection, and any later change triggers a warning (man-in-the-middle protection)

## Supported servers

The client depends only on standard SSH/SFTP and is not tied to a specific operating system. Pick any of the following for the server side:

| Server OS | Notes |
|---|---|
| Linux (Ubuntu / CentOS / Debian / Alma, etc.) | OpenSSH ships with the SFTP subsystem, works out of the box |
| Windows Server 2019 / 2022, Windows 10 / 11 | Just enable the built-in "OpenSSH Server" optional feature (PowerShell: `Add-WindowsCapability -Online -Name OpenSSH.Server~~~~0.0.1.0`), then `Start-Service sshd` |
| Third-party SFTP servers | Standard implementations such as Bitvise, Cerberus and FreeSSHd work as well |

A few differences on Windows servers:

- Remote paths use the drive-letter form `/C:/Users/<username>`; after connecting you are taken to that account's home directory
- The permissions column shows the Unix permission bits emulated by OpenSSH, not Windows ACLs
- Compatibility directories in the user profile (`Application Data`, `Cookies`, `Local Settings`, `My Documents`, etc.) are system junctions; OpenSSH supports them only partially, so some of them may not be enterable

## Operations and shortcuts

| Action | Entry point |
|---|---|
| Connect / Disconnect | "Connect" and "Disconnect" on the toolbar; `Ctrl+N` opens the connection dialog |
| Upload / Download | Toolbar buttons, drag-and-drop, double-click a remote file to download |
| Browse local directory | Browse button on the right of the local path box, `Ctrl+B` |
| New folder / New file | Toolbar / context menu |
| Rename / Delete | Toolbar / context menu (delete supports multi-select and recursive folders) |
| Move | Context menu "Cut" → context menu on the target directory "Paste into current directory"; or drag onto a folder row in the list |
| Refresh / Parent directory | Toolbar, `F5` to refresh |
| Force overwrite | `Shift` + click "Upload/Download", or hold `Shift` while dragging |

## Transfer rules

| Target vs. source | Behavior |
|---|---|
| Target does not exist | Transfer from the beginning |
| Target is smaller (leftover from an interruption) | Resume transfer |
| Same size and target time not earlier than source (2-second tolerance) | Skip, no transfer |
| Same size but target time is earlier | Treated as a stale file, overwrite from the beginning |
| Target is larger | Overwrite from the beginning |
| Transfer cancelled or connection lost | Keep the transferred part, can continue next time |

## Build

### Dependencies

- Visual Studio 2022 (MSVC x64) and CMake ≥ 3.20
- Qt 5.12+ (Widgets, Network modules)
- libssh2 static library (WinCNG backend, no third-party DLL dependencies)

### Compile

```bash
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 ^
      -DCMAKE_PREFIX_PATH=<Qt5 install dir> ^
      -DLIBSSH2_ROOT=<libssh2 install dir>
cmake --build build --config Release
```

The output is `build/Release/FileBridge.exe`.

### Packaging and release

Copy the exe into a release directory and use the tool shipped with Qt to add the runtime libraries:

```bash
windeployqt --release --no-translations --no-opengl-sw <release dir>/FileBridge.exe
```

Distribute the release directory as a whole and it runs (the Qt runtime libraries are already included).

> Note: `windeployqt` does not copy Qt's own external dependencies. If Qt comes from conda or MSYS2, `Qt5Network` also needs `libssl-3-x64.dll` and `libcrypto-3-x64.dll`; `FileBridge.exe` additionally needs the MSVC runtime `MSVCP140.dll`, `MSVCP140_1.dll`, `MSVCP140_2.dll`, `VCRUNTIME140.dll` and `VCRUNTIME140_1.dll`. Missing any of them makes the app fail with "cannot find xxx.dll" on another machine. All of these ship in this repository's release package, so copy the **whole folder**, not only the exe.

## Configuration and security

- Connection parameters, host fingerprints and the last local directory are stored in the registry `HKCU\Software\FileBridge\FileBridge`
- "Remember password" stores the password **in plain text locally**; use it only on a personal computer and do not enable it on a shared machine
- On the first connection the server host public key fingerprint is recorded, and a dialog appears if the fingerprint changes
- The program collects and uploads no data

## Directory structure

```
├─ CMakeLists.txt        # Build script (Qt5 + libssh2)
├─ res/                  # Icons, resource manifest and Windows version info
│  ├─ app.ico            # Multi-size application icon
│  ├─ app.rc             # Icon + VERSIONINFO
│  ├─ icons/             # UI line icons (SVG)
│  └─ resources.qrc
└─ src/
   ├─ main.cpp           # Entry point: style, single-instance control
   ├─ mainwindow.*       # Main window: dual panes, toolbar, drag-and-drop, tray, transfer progress
   ├─ fileview.*         # Drag-and-drop enabled file list view
   ├─ connectdialog.*    # Connection dialog
   ├─ sftpsession.*      # SFTP protocol layer: directory listing, upload/download, resume, file operations
   ├─ sshworker.*        # Worker thread: task queue, cancellation, progress callbacks
   └─ entrytablemodel.*  # File list data model
```

## Known limitations

- Resume is based on file size and modification time, with no content hash verification
- Resume transfer requires server support for `sftp_seek64` (all OpenSSH versions support it)
- Only password-authenticated SFTP is supported; key-based login and proxies are not supported yet
- Windows desktop only; other platforms are not supported

## License

[MIT](LICENSE)