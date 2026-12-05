# Universal Emoji Packer

把自定义图片打包成基岩版 glyph 字体资源包的小工具。至少选 2 张图片，自动切格、拼页、生成配置。

## 用法

1. 点「添加图片（可多选，至少 2 张）」，选你的图（png/jpg/jpeg）
2. 填表情包名称
3. 选输出目录（默认 `./output`）
4. 选格子尺寸：
   - 高清 32px → 每页 512×512（PC / UOS 高清屏用这个）
   - 轻量 16px → 每页 256×256（老手机用这个）
5. 点「生成资源包」
6. 生成的 `emoji_custom_config.json` 里是完整映射；要复制的话直接点「复制配置到剪贴板」，或者点文本框 **Ctrl+A 全选 → Ctrl+C 复制 → Ctrl+V 粘贴**

## 输出

```
output/
  font/
    glyph_E0.png      # 第 1 页，对应 U+E000 起
    glyph_E1.png      # 第 2 页（超过 256 张图才会有）
  emoji_custom_config.json
```

PUA 从 `U+E000` 开始，每页 16×16 = 256 个槽，顺序和图片选择顺序一致。

## 各平台状态

| 平台 | 状态 | 说明 |
|---|---|---|
| Windows | ✅ 可构建 | GitHub Actions 产出 `UniversalEmojiPacker.exe` |
| Linux | ✅ 已本地编过 | 输出 `UniversalEmojiPacker-linux` |
| macOS | ✅ Actions 构建 | 输出 `.app` |
| Android | ⚠️ 需桥接 | SDL2 + ImGui 能跑，但「选图」要接系统相册，见 `mobile/README.md` |
| iOS | ⚠️ 需签名 | Xcode 工程 + 开发者证书，见 `mobile/README.md` |

## 自己编译

```bash
cmake -S exe -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

依赖（CMake 自动拉取）：Dear ImGui 1.90.9、SDL2 2.30.8。

## 代码结构

- `src/packer.cpp` — 核心：读图、缩放、切格、拼页、写 PNG、生成 JSON（纯标准库 + stb）
- `src/main.cpp` — ImGui 界面
- `src/filedialog.cpp` — 跨平台文件选择（Win32 / osascript / zenity）
- `third_party/stb_image.h`、`stb_image_write.h`

## 许可

MIT，见仓库根目录 LICENSE。
