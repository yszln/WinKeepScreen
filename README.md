# KeepScreen

基于 C 语言编写的轻量级 Windows 保持操作（防休眠/防锁屏）托盘工具。

## 功能特性

- **5 分钟无操作微移鼠标**：通过 `GetLastInputInfo` 检测系统空闲时间，超过 5 分钟无操作时使用 `SendInput` 随机微移鼠标 1~3 像素。
- **锁屏状态不操作**：监听 `WM_WTSSESSION_CHANGE`（`WTS_SESSION_LOCK` / `WTS_SESSION_UNLOCK`）并结合 `OpenInputDesktop` 检查，锁屏期间完全停止模拟操作。
- **开机自启动**：支持通过系统托盘菜单随时开启/关闭开机自启动（写入 `HKCU\Software\Microsoft\Windows\CurrentVersion\Run`）。
- **安装模式**：
  - 提供标准 Windows 安装包 `KeepScreen-Setup.exe`（Inno Setup 打包，支持安装向导、开始菜单快捷方式、开机自启动选项及卸载）。
  - 同时支持便携版命令行安装模式：`KeepScreen.exe --install` / `KeepScreen.exe --uninstall`。
- **系统托盘控制**：右键托盘图标可查看当前状态（运行中/已锁屏/已暂停）、暂停或恢复、开关开机自启动、退出程序。
- **GitHub 自动构建**：通过 `.github/workflows/build.yml` 自动编译 `KeepScreen.exe` 并打包 `KeepScreen-Setup.exe`。

## 本地编译

环境要求：MinGW-w64 (`gcc`、`windres`)

```powershell
# 如果已安装 make：
make

# 或直接使用 gcc 编译：
mkdir build -Force
windres res/app.rc -O coff -o build/app.res
gcc -std=c11 -Wall -Wextra -Werror -O2 -DUNICODE -D_UNICODE -Isrc -c src/main.c -o build/main.o
gcc -std=c11 -Wall -Wextra -Werror -O2 -DUNICODE -D_UNICODE -Isrc -c src/keepalive.c -o build/keepalive.o
gcc -std=c11 -Wall -Wextra -Werror -O2 -DUNICODE -D_UNICODE -Isrc -c src/autostart.c -o build/autostart.o
gcc -std=c11 -Wall -Wextra -Werror -O2 -DUNICODE -D_UNICODE -Isrc -c src/tray.c -o build/tray.o
gcc build/main.o build/keepalive.o build/autostart.o build/tray.o build/app.res -municode -mwindows -s -lwtsapi32 -lshell32 -luser32 -ladvapi32 -o build/KeepScreen.exe
```

## 命令行参数

- `KeepScreen.exe`：后台托盘运行
- `KeepScreen.exe --install`：安装到 `%LOCALAPPDATA%\KeepScreen` 并开启开机自启动
- `KeepScreen.exe --uninstall`：停止运行、移除开机自启动并删除安装文件
- `KeepScreen.exe --silent`：配合 `--install` 或 `--uninstall` 静默执行
- `KeepScreen.exe --help`：显示帮助信息
