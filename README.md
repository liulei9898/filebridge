# FileBridge（文件桥）

[简体中文](README.md) | [English](README.en.md) | [日本語](README.ja.md) | [한국어](README.ko.md)

[![Release](https://img.shields.io/github/v/release/liulei9898/filebridge?label=release&color=2f6feb&logo=github)](https://github.com/liulei9898/filebridge/releases/latest)
[![Downloads](https://img.shields.io/github/downloads/liulei9898/filebridge/total?color=2f6feb)](https://github.com/liulei9898/filebridge/releases)
[![Platform](https://img.shields.io/badge/platform-Windows%2010%20%7C%2011%20x64-0f7b4f)](https://github.com/liulei9898/filebridge/releases)
[![License](https://img.shields.io/badge/license-MIT-2f6feb)](LICENSE)

Windows 桌面端的 SFTP 文件传输工具，用于在本地与远程服务器（Linux、Windows Server 等）之间拖拽式上传、下载和管理文件。客户端运行在 Windows 10/11 x64；服务器端只要提供标准 SSH/SFTP 服务即可，**Linux（Ubuntu/CentOS/Debian）与 Windows Server（OpenSSH）均已实测通过**。基于 **C++ / Qt 5** 编写，传输层使用 **libssh2**，单文件绿色部署，无需安装 Python 或其他运行时。

[![C++](https://img.shields.io/badge/C%2B%2B-17-00599c?logo=cplusplus&logoColor=white)](#)
[![Qt](https://img.shields.io/badge/Qt-5.15-41cd52?logo=qt&logoColor=white)](#)
[![libssh2](https://img.shields.io/badge/libssh2-SFTP-6b7c93)](#)

## 功能

- **双栏界面**：左侧本地目录、右侧远程目录，路径栏可直接输入跳转
- **多语言界面**：简体中文 / English / 日本語 / 한국어，工具栏语言按钮切换后自动重启生效；也可用 `--lang en` 启动参数或跟随系统语言
- **拖拽传输**：本地文件/文件夹拖到右侧即上传（文件夹自动递归建目录）；远程文件拖到左侧即下载；也可从 Windows 资源管理器直接拖入
- **服务器文件管理**：新建文件、新建文件夹、重命名、剪切/粘贴移动、递归删除、刷新、上级目录
- **大文件进度**：按 256 KB 分块实时刷新，显示当前文件、已传/总量、百分比，可中途取消
- **断点续传**：按「文件大小 + 修改时间」判断，自动从中断处继续，已完成文件自动跳过
- **强制覆盖**：按住 `Shift` 执行上传/下载，忽略续传与跳过判断，一律从头覆盖
- **单实例运行**：重复启动不会开出第二个窗口，而是唤醒已有窗口
- **最小化到托盘**：最小化后常驻托盘，双击图标恢复，托盘菜单退出
- **主机指纹校验**：首次连接记录服务器指纹，之后指纹变化会告警（防中间人）

## 支持的服务器

客户端只依赖标准 SSH/SFTP，不绑定特定操作系统。服务器端任选其一：

| 服务器系统 | 说明 |
|---|---|
| Linux（Ubuntu / CentOS / Debian / Alma 等） | OpenSSH 自带 SFTP 子系统，开箱可用 |
| Windows Server 2019 / 2022、Windows 10 / 11 | 启用内置「OpenSSH 服务器」可选功能即可（PowerShell：`Add-WindowsCapability -Online -Name OpenSSH.Server~~~~0.0.1.0`），随后 `Start-Service sshd` |
| 第三方 SFTP 服务端 | Bitvise、Cerberus、FreeSSHd 等标准实现同样可用 |

Windows 服务器上的几点差异：

- 远程路径使用盘符形式 `/C:/Users/用户名`，连接后会自动进入该账号主目录
- 权限列显示的是 OpenSSH 模拟的 Unix 权限位，不代表 Windows ACL
- 用户目录下的兼容性目录（`Application Data`、`Cookies`、`Local Settings`、`My Documents` 等）是系统 junction，OpenSSH 对它们支持不完整，个别目录可能无法进入

## 操作与快捷键

| 操作 | 入口 |
|---|---|
| 连接 / 断开 | 工具栏「连接」「断开」，`Ctrl+N` 打开连接对话框 |
| 上传 / 下载 | 工具栏按钮、拖拽、双击远程文件下载 |
| 本地目录浏览 | 本地栏路径框右侧的浏览按钮，`Ctrl+B` |
| 新建文件夹 / 新建文件 | 工具栏 / 右键菜单 |
| 重命名 / 删除 | 工具栏 / 右键菜单（删除支持多选、文件夹递归） |
| 移动 | 右键「剪切」→ 目标目录右键「粘贴到当前目录」；或拖到列表中的文件夹行 |
| 刷新 / 上级目录 | 工具栏，`F5` 刷新 |
| 强制覆盖 | `Shift` + 点击「上传/下载」，或拖拽时按住 `Shift` |

## 传输规则

| 目标与源的关系 | 行为 |
|---|---|
| 目标不存在 | 从头传输 |
| 目标更小（中断残留） | 断点续传 |
| 大小一致且目标时间不早于源（容差 2 秒） | 跳过，不传 |
| 大小一致但目标时间更早 | 视为过期文件，从头覆盖 |
| 目标更大 | 从头覆盖 |
| 传输取消或断网 | 保留已传部分，下次可继续 |

## 构建

### 依赖

- Visual Studio 2022（MSVC x64）与 CMake ≥ 3.20
- Qt 5.12+（Widgets、Network 模块）
- libssh2 静态库（WinCNG 后端，无第三方 DLL 依赖）

### 编译

```bash
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 ^
      -DCMAKE_PREFIX_PATH=<Qt5 安装目录> ^
      -DLIBSSH2_ROOT=<libssh2 安装目录>
cmake --build build --config Release
```

产物为 `build/Release/FileBridge.exe`。

### 打包发布

把 exe 拷到一个发布目录，用 Qt 自带工具补齐运行库：

```bash
windeployqt --release --no-translations --no-opengl-sw <发布目录>/FileBridge.exe
```

发布目录整体分发即可运行（已包含 Qt 运行库）。

> 注意：`windeployqt` 不会带上 Qt 自身的外部依赖。若 Qt 来自 conda 或 MSYS2，`Qt5Network` 还需要 `libssl-3-x64.dll`、`libcrypto-3-x64.dll`；同时 `FileBridge.exe` 依赖 MSVC 运行库 `MSVCP140.dll`、`MSVCP140_1.dll`、`MSVCP140_2.dll`、`VCRUNTIME140.dll`、`VCRUNTIME140_1.dll`。缺任意一个，别人机器上会直接弹「找不到 xxx.dll」。这些文件都在本仓库的发布包内，拷给对方时**整个文件夹一起拷**，不要只拷 exe。

## 配置与安全

- 连接参数、主机指纹、上次所在本地目录保存在注册表 `HKCU\Software\FileBridge\FileBridge`
- 「记住密码」为**本地明文存储**，仅在个人电脑上使用；公用机器请勿勾选
- 首次连接会记录服务器主机公钥指纹，指纹变化时会弹窗提示
- 程序不收集、不上传任何数据

## 目录结构

```
├─ CMakeLists.txt        # 构建脚本（Qt5 + libssh2）
├─ res/                  # 图标、资源清单与 Windows 版本信息
│  ├─ app.ico            # 多尺寸程序图标
│  ├─ app.rc             # 图标 + VERSIONINFO
│  ├─ icons/             # 界面线性图标（SVG）
│  └─ resources.qrc
└─ src/
   ├─ main.cpp           # 入口：样式、单实例控制
   ├─ mainwindow.*       # 主窗口：双栏、工具栏、拖拽、托盘、传输进度
   ├─ fileview.*         # 支持拖拽的文件列表视图
   ├─ connectdialog.*    # 连接对话框
   ├─ sftpsession.*      # SFTP 协议层：列目录、上传下载、续传、文件操作
   ├─ sshworker.*        # 工作线程：任务队列、取消、进度回调
   └─ entrytablemodel.*  # 文件列表数据模型
```

## 已知限制

- 续传依据文件大小与修改时间，不做内容哈希校验
- 断点续传依赖服务端支持 `sftp_seek64`（OpenSSH 均支持）
- 仅支持密码认证的 SFTP，暂未支持密钥登录与代理
- 仅面向 Windows 桌面，未适配其它平台

## 许可证

[MIT](LICENSE)