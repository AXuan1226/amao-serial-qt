# 阿猫串口 V2.0 · Qt 6 重构版

[![Release](https://img.shields.io/github/v/release/AXuan1226/amao-serial-qt?display_name=tag)](https://github.com/AXuan1226/amao-serial-qt/releases)
[![Qt](https://img.shields.io/badge/Qt-6.8-41CD52?logo=qt&logoColor=white)](https://www.qt.io/)
[![C++](https://img.shields.io/badge/C++-17-00599C?logo=cplusplus&logoColor=white)]()
[![Platform](https://img.shields.io/badge/Platform-Windows%20x64-0078D4?logo=windows&logoColor=white)]()
[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)

基于 **阿猫** 原创作品《阿猫串口调试助手 V2.0》重构的 Qt 6 串口调试工具。

本项目通过逆向分析原版 WinForms（.NET Framework 2.0）程序的界面与行为，按原版 **959×585** 主界面尺寸、控件坐标、字体、颜色与锚点规则，使用 **C++17 + Qt 6 Widgets** 重新实现，并提供单文件 Windows EXE，下载后双击即可运行。

> **非官方重构版 · 版权与致谢**  
> 原版《阿猫串口调试助手 V2.0》由 **阿猫** 原创，原程序及原界面设计、名称等权利归原作者阿猫所有。本项目是基于原作者作品的**非官方** Qt 重构版，与原作者不存在隶属或委托关系；界面顶部、“关于”及“使用说明”中均明确标注原作者与“基于阿猫原创作品重构”。本重构版仅供学习交流使用。如原作者认为本项目有不妥之处，请联系我调整署名或下架相关内容。

## 界面截图

![界面截图](docs/screenshot.png)

> 界面尺寸、控件位置、字体与颜色均按原版复刻；截图中的 COM 口/发送内容等来自本机已保存配置。

## 下载与运行

请从 [Releases](https://github.com/AXuan1226/amao-serial-qt/releases) 下载单文件版本：

```text
AmaoSerialQt.exe
```

- **单个 exe 即可运行**，不需要 zip，也不需要额外的 DLL / 插件目录。
- 首次运行会把内嵌的 Qt 运行库、平台插件、图标与中文翻译释放到 `%LOCALAPPDATA%\AmaoSerialQt\runtime_<内容ID>` 并启动主程序，之后直接复用缓存。
- 如果 `%LOCALAPPDATA%` 不可写，会依次回退到“单文件所在目录\AmaoSerialQt_runtime”和 `%TEMP%\AmaoSerialQt`。
- 设置保存在 `%APPDATA%\AmaoSerialQt\AmaoSerialQt.ini`。
- 首次运行且本程序尚无配置时，会自动读取原版保存在注册表 `HKCU\Software\VB and VBA Program Settings\SerialPort1\...` 的配置（串口、发送内容、校验方式、字节序等），使其与继续使用原版时的状态一致。

### Windows SmartScreen 提示说明

如果下载或复制后 Windows 弹出“Windows 已保护你的电脑 / Microsoft Defender SmartScreen 阻止了无法识别的应用启动”，这是因为发布文件**尚未进行受信任的代码签名**，或浏览器/传输工具给文件添加了 Mark-of-the-Web（Zone.Identifier）。SmartScreen 属于系统安全策略，无法在程序代码里绕过。

- 本地临时解决（去掉下载标记）：
  - 右键 `AmaoSerialQt.exe` → 属性 → 常规 → 勾选“解除锁定” → 确定；
  - 或在 PowerShell 中执行：
    ```powershell
    Unblock-File .\AmaoSerialQt.exe
    ```
- 若提示“更多信息”，可点击后选择“仍要运行”（请确认文件来自本仓库的官方 Release）。
- 面向所有用户彻底消除该提示：需要为发布文件购买并配置**受信任的代码签名证书**（Azure Trusted Signing、OV/EV 代码签名证书等）。EV 证书通常可较快建立 SmartScreen 信誉；开源项目也可关注 SignPath Foundation 等免费签名服务。

本仓库的打包脚本已支持可选的代码签名（见下文“重新生成单文件 exe”），配置证书后即可自动签名最终单文件和内嵌主程序。

## 功能特性

- 串口参数：COM1~COM20、波特率 110~921600、数据位 5~8、校验位、停止位 1 / 1.5 / 2
- 打开/关闭串口与状态指示
- 3 个独立发送区：十六进制/文本（GB2312/GBK）、定时发送、清空、打开文件发送
- 发送 3 区支持“实时”：每次发送前重新读取所选文件
- 校验：Sum、CRC8（Poly 0x07）、CRC16/MODBUS、CRC32（IEEE）
- 校验结果字节序：仅低字节、低高、高低；原版非模态校验设置窗口（F3）实时生效
- 自增发送：起始字节 n、步长、1~4 字节周期（小端），支持“自增时发送区自动校验”
- 接收显示：十六进制/普通字符、不显示日期/时间、仅显示数据、不显示发送、自动清空（>32 行）
- 过滤帧关键字、同步高亮接收关键字、查找关键字（7 色循环高亮）
- 收/发帧数与字节数统计及清零、暂停显示（F2）、接收数据保存到文件、保存当前显示区
- 高级接收合并延时、辅助时钟（秒表）、自动校验首次提示
- 快捷键：Ctrl+1/2/3、Alt+1/2/3、Ctrl+S、Alt+C、F2、F3

## 与原版的差异

### 移除内容（广告 / 推广相关）

- 移除顶部推广网站链接、底部推广链接
- 移除“源代码 / 代码获取 / Share”按钮及弹窗
- 移除启动时联网更新推广链接的逻辑
- 清理使用说明中的推广、课程、网址、QQ 群等内容，仅保留功能说明与原作者署名
- 界面顶部改为非链接署名：`基于阿猫原创作品重构`、`原作者：阿猫`

### 功能修正与改进

- 修正 1.5 停止位在原版中实际映射为 2 停止位的问题
- 十六进制解析支持连续输入、`0x` 前缀、逗号分隔，并给出明确错误提示
- 定时发送遇到非法十六进制数据时自动停止，不再反复弹窗
- 默认保存路径从 `C:\Program Files` 回退到用户“文档”目录
- 查找关键字支持到末尾自动回绕
- 提供单文件自解压 exe，避免依赖完整目录或 zip

### 界面还原

- 主窗口客户区保持原版 **959×585**（高 DPI 下按 Windows 缩放比例显示，125% 时外框约 1217×778）
- 背景色、字体、控件文本、控件坐标、大小、Anchor 规则与原版一致
- 三行发送区、右侧“发送后值自加”组、数据区与校验设置窗口均按原版位置
- 校验方式设置、高级设置、辅助时钟、使用说明、关于、自动校验提示窗口按原版尺寸与坐标重建
- 原版图标与时钟手机背景图未在仓库中分发；当前 `resources/app.ico` 与 `resources/clock_bg.png` 为项目自制资源，可用 `tools/generate_assets.ps1` 重新生成
- 逆向分析产生的反编译文件、原始截图与原版二进制文件不包含在本仓库中（本地 `reverse/` 已列入 `.gitignore`）

## 配置与保存

- 配置文件：`%APPDATA%\AmaoSerialQt\AmaoSerialQt.ini`（QSettings INI）
- 默认保存数据文件：`文档\amao_serial_data.txt`
- 默认十六进制显示；文本收发使用 GBK（兼容 GB2312）
- 接收合并延时默认 25 ms（高级设置中可调 1~5000 ms）

## 从头构建

### 环境

- Windows x64
- Qt 6.8.3（`msvc2022_64`；至少需要 Widgets、SerialPort、Core5Compat）
- CMake、Ninja、Visual Studio（MSVC）

### 编译

```powershell
cmd /c "call \"C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat\" && C:\Qt\Tools\CMake_64\bin\cmake.exe -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=C:\Qt\6.8.3\msvc2022_64 && C:\Qt\Tools\CMake_64\bin\cmake.exe --build build"
```

### 运行协议单元测试

```powershell
$env:PATH = "C:\Qt\6.8.3\msvc2022_64\bin;$env:PATH"
.\build\test_protocol.exe
```

当前 8 项协议单元测试全部通过：CRC8 / CRC16-MODBUS / CRC32 标准向量、校验字节序、十六进制解析、自增逻辑、GBK 编解码。

### 重新生成单文件 exe

```powershell
python tools\package_single_exe.py
```

说明：`launcher/launcher.cpp` 为纯 Win32 自解压启动器（静态链接 CRT，不依赖 Qt）；`tools/package_single_exe.py` 会把 Qt DLL、MSVC 运行库、`platforms/qwindows.dll`、`imageformats/qico.dll`、`translations/qt_zh_CN.qm` 及主程序追加到启动器末尾，生成 `release\AmaoSerialQt.exe`。

如需签名，可在打包前设置以下环境变量，脚本会在打包时自动调用 `signtool.exe`：

```powershell
# 方式一：使用证书存储中的代码签名证书（推荐）
$env:SIGN_CERT_SHA1 = "你的证书 SHA1 指纹"
$env:SIGNTOOL = "C:\Program Files (x86)\Windows Kits\10\bin\10.0.26100.0\x64\signtool.exe"
python tools\package_single_exe.py

# 方式二：使用 PFX 文件
$env:SIGN_PFX = "C:\path\to\cert.pfx"
$env:SIGN_PFX_PASSWORD = "cert-password"
python tools\package_single_exe.py
```

启动器已支持在文件尾部追加 Authenticode 签名数据（会从文件末尾向前扫描定位内嵌运行库目录），因此签名不会影响自解压启动。

### 重新生成图标和辅助时钟背景

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File tools\generate_assets.ps1
```

## 目录结构

```text
src/                    主程序源码（Qt 6 Widgets / C++17）
  protocol.*            CRC / 字节序 / 十六进制 / 自增 / GBK 编解码
  mainwindow.*          主窗口、串口、收发显示、发送区、配置保存
  checksumdialog.*      校验方式设置窗口
  advanceddialog.*      高级接收延时与快捷键说明
  clockdialog.*         辅助时钟 / 秒表
  textdialog.*          使用说明、关于、自动校验首次提示
launcher/               单文件 exe 自解压启动器（Win32）
tools/
  package_single_exe.py 单文件打包脚本
  generate_assets.ps1   图标与时钟背景生成脚本
tests/                  协议单元测试与可选的窗口预览工具
resources/              图标、背景与 Qt 资源文件
docs/                   项目截图
```

## 已知限制

- 目前仅针对 Windows x64 构建与验证
- 串口收发依赖实际硬件；当前在无真实串口设备的条件下通过协议单元测试、界面启动与单文件启动验证，实际设备兼容性待社区验证
- 文本编码仅实现原版的 GB2312/GBK，不包含 UTF-8 文本模式

## 参与贡献

欢迎提交 Issue 和 Pull Request，详见 [CONTRIBUTING.md](CONTRIBUTING.md)。  
提交前请确保：

- 不提交反编译得到的原版源码、原版二进制文件、原版图标/背景等未授权资源
- 保持对原作者阿猫的署名，不引入推广/广告内容
- 协议相关改动请补充或更新 `tests/test_protocol.cpp`

## 许可

- 本项目新增与重写的代码采用 **MIT License**，见 [LICENSE](LICENSE)
- 原版《阿猫串口调试助手 V2.0》的界面设计、名称及其原素材版权归原作者阿猫所有，不在本项目 MIT 许可范围内
- 本项目分发的 Qt 6 运行库、Qt 翻译文件、MSVC 运行库等第三方组件遵循各自许可，详见 [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md)

## 致谢

感谢原作者 **阿猫** 创作了《阿猫串口调试助手 V2.0》，其简洁实用的界面与功能设计是本项目的基础。  
本项目仅基于其公开作品进行学习性质的重构，再次向原作者致谢。
