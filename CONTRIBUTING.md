# Contributing

感谢对 **阿猫串口 V2.0 · Qt 6 重构版** 的关注！

## 基本原则

1. 本项目是 **非官方** Qt 重构版，原版《阿猫串口调试助手 V2.0》的版权归原作者 **阿猫** 所有。
   请保持界面、关于窗口及文档中的原作者署名，不要冒充官方版本。
2. **不要提交**原版可执行文件、反编译源码、原始截图、原版图标/背景等未获授权的资源。
   `reverse/`、`dist/`、`release/`、`build/` 等目录已在 `.gitignore` 中忽略。
3. 不要重新引入推广链接、广告或与串口调试无关的商业内容。
4. 提交代码即表示你同意以 MIT License 授权你的贡献；第三方组件请遵循其各自许可。

## 开发流程

1. Fork 仓库并创建分支：
   ```bash
   git checkout -b feature/your-feature
   ```
2. 使用 Qt 6.8.3 (msvc2022_64) 与 CMake/Ninja 构建（详见 README）。
3. 运行协议单元测试：
   ```powershell
   $env:PATH = "C:\Qt\6.8.3\msvc2022_64\bin;$env:PATH"
   .\build\test_protocol.exe
   ```
4. 协议、校验、十六进制解析、自增逻辑等改动请补充 `tests/test_protocol.cpp`。
5. 界面改动请保持原版布局风格；如调整控件位置，请在 PR 中说明原因并附截图。
6. 提交 Pull Request，说明改动内容、测试结果和可能影响的平台。

## Issue 反馈

反馈问题时请尽量提供：

- Windows 版本、显示缩放比例
- 程序版本（Release / 提交号）
- 复现步骤、期望结果与实际结果
- 若涉及串口通信：串口参数、发送内容（十六进制）、接收到的数据格式

## 资源生成

如果需要更新图标或辅助时钟背景：

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File tools\generate_assets.ps1
```

生成脚本应保持所有资源为原创绘制内容，不要从原版程序中提取图片。
