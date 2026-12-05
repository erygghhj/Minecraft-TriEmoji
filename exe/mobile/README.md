# 移动端构建说明

核心 `src/packer.cpp` 是纯标准库，五个平台通用，移动端只需要套一层壳。

## Android

1. 用 SDL2 自带的 `android-project` 模板做壳
2. 把 `src/`、`third_party/`、`imgui` 的 backend 一起编进 `libmain.so`
3. 选图不要用 `filedialog.cpp`（那是桌面用的），换成
   `Intent.ACTION_OPEN_DOCUMENT` 或 `ActivityResultContracts.PickMultipleVisualMedia`，
   拿到 Uri 后用 `ContentResolver.openInputStream` 读字节，再交给 `BuildPack`
4. 输出目录用 `getExternalFilesDir(null)`，不需要存储权限

## iOS

1. Xcode 建一个 Swift/ObjC 壳，编 `packer.cpp` 进去
2. 选图用 `PHPickerViewController`（多选）
3. 输出到 App 沙盒 `Documents`，再通过「共享」导出
4. 必须真实设备签名才能装，免费账号也能跑 7 天

## 已知限制

- ImGui 的触摸操作可以正常点按钮、滚动列表
- 移动端屏幕小，建议把窗口按屏幕尺寸铺满，`ImGui::SetNextWindowSize(io.DisplaySize)`
- 大图在手机上解码占内存，建议先限制每张图不超过 4096×4096
