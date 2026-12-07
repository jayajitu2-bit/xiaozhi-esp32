基于 ESP32-S3CAM 开发板，搭配 OV2640 摄像头和 ST7735 128×160 LCD。

本固件将 LCD 设置为横屏显示（逻辑分辨率 160×128），摄像头方向保持默认。
摄像头会占用 ESP32-S3 的 USB GPIO19/20；LCD SPI 也复用 GPIO19/20，因此接入 LCD 时不能使用这些引脚进行 USB 调试。引脚分配请参照 `config.h`。

## 编译和烧录

在项目根目录执行：

```bash
python3 scripts/build.py bread-compact-wifi-s3cam --name bread-compact-wifi-s3cam
idf.py build flash
```
