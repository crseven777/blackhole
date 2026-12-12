# Event Horizon — Relativistic Black Hole Renderer

面向 Ubuntu 22.04 amd64 的 C++17 / OpenGL 4.5 桌面应用。启动时采用宽银幕影片的 Kerr 薄盘预设，GPU 从有限距离观察者逐像素反向积分零测地线。Kerr、体积辐射转移和传播时间均可在 GLSL 与 CUDA 上运行。

**[播放 Phase 7 体积盘成片](outputs/Event-Horizon-Plasma.mp4)** · [使用指南与验收数据](docs/PHASE7.md)

![体积盘第十秒](outputs/screenshots/plasma.png)

**[播放 Event Horizon 宽银幕成片](outputs/Event-Horizon.mp4)** · [轻量版](outputs/Event-Horizon-HD.mp4)

![视频第 11 秒](outputs/screenshots/film.png)

### 成片与实时预演

在桌面应用按 F9 进入或退出 18 秒的无界面运镜预演。实时预演为 1920×804 单采样，不播放音频，结束后恢复原来的视角。成片是 3840×1608、24 FPS、432 帧的 H.264 视频，每像素 2×2 子采样，附原创 48 kHz 立体声配乐。用播放器直接打开上面的 MP4 即可观看。

`bash scripts/film.sh` 重新编译并渲染影片，需要带 libx264 和 AAC 编码器的 FFmpeg。相机参数在 src/renderer/film.hpp，固定使用 a/M=0.58、顺行 ISCO 内缘、26 M 外缘，从 70 M 推进到 41 M，仰角由 5.8° 降至 1.92°。镜头独立于用户预设。几何由 Kerr 积分产生，film.glsl 和 optics.glsl 对高光、湍流和多尺度辉光进行艺术处理，压缩了物理增亮比。科学视图绕过这套调色。若需要物理基准，将 Spin 设为 0，关闭 Rendering 中的 Film print，并把 Emission 调回 1.35。

`bash scripts/mix.sh` 使用 .deps/picture.mp4 重新合成声音并输出成片，无需重跑 GPU。配乐由 simulation/score.py 数值合成，没有使用电影音轨。

[3840×2160 四重采样](outputs/screenshots/offline.png) · [环绕短片](outputs/orbit.mp4) · [桌面窗口](outputs/screenshots/desktop.png) · [Kerr 示例](outputs/screenshots/kerr.png) · [体积盘](outputs/screenshots/volume.png)

## 开始使用

本机已完成构建。从工作区根目录执行 `bash black-hole-renderer/scripts/run.sh`。首次在其他电脑上使用时，进入工程执行以下命令。

```bash
cd black-hole-renderer
bash scripts/setup.sh
bash scripts/build.sh
bash scripts/run.sh
```

需要 X11 图形会话、OpenGL 4.5 Core 驱动、GCC、CMake 3.22+、curl、dpkg 和带 venv 的 Python 3。若基础工具缺失，可由管理员运行 `sudo apt install build-essential cmake curl python3-venv`。脚本只将下载内容解包至 .deps，在 .venv 中安装验证工具，不替换驱动或系统 Python。首次下载需访问 Ubuntu、GitHub、PyPI。后续运行可离线。检测到 /dev/nvidia0 时默认请求 NVIDIA PRIME，用 `PRIME=0 bash scripts/run.sh` 交给系统选择。

### 观察与对照

| 操作 | 功能 |
|---|---|
| 鼠标左键拖动、滚轮 | 环绕或改变视线，调整 FOV |
| WASD、Q/E、Shift | 环绕模式改变半径和方位、仰角。飞行模式前后、侧移、升降，Shift 加速 |
| F9 | 宽银幕运镜预演 |
| F、R | 切换自由飞行，恢复默认相机 |
| H、空格、Esc | 隐藏面板、暂停盘面时钟、退出。自动环绕独立于时钟 |
| F12 或 PNG | 输出当前内部分辨率的无界面 PNG |
| 4K 4 spp | 当前机位固定 16:9，2×2 子像素直接积分，HDR 平均后导出。保存期间主线程会短暂等待 |
| Save preset / Load preset | 保存或载入 outputs/session.txt，记录参数和相机，不存动画时刻 |

展开右栏 Camera 调整距离、仰角、滚转、质量和自旋。距离以当前 M 计，质量滑块改变物理长度和时钟尺度。自旋可在 −0.998 至 +0.998 间调节，零值恢复史瓦西。调节时内缘跟随 ISCO，负值对应黑洞与盘反向旋转。Disk and radiation 下可控制温度、发光和辐射。关闭物理开关用于对照，面板会提示。Rendering 提供 540p、720p、1080p、1440p、2160p 五档及倍率。步长减小时应相应增加步数预算。关闭 Ray cache 可强制每帧重新积分。

### 科学模式

![轨迹分析与盘面交点阶数](outputs/screenshots/science.png)

右栏 Cinema 下拉框可切换网格、捕获与逃逸、步数、频移、交点阶数、守恒残差及碰撞参数。单击画面读取一条 GPU 光线的分类和数值。亮粉色表示超限，交点图中的玫红色表示第三次及更高次穿越。关闭 Disk 可直接观察[捕获区域](outputs/screenshots/sky2.png)或[背景网格](outputs/screenshots/sky1.png)。对比[无频移](outputs/screenshots/no-shift.png)、[关闭透镜](outputs/screenshots/flat.png)与[高仰角](outputs/screenshots/high.png)。

Orbit analysis 对当前自旋求解独立的赤道面入射轨迹。拖动 Lz/E 或用 Capture / Escape 选择临界轨道两侧的样本，Reverse 反转入射角动量。参考圆依次表示外视界、所选方向的赤道圆光轨和盘的 ISCO。单击主画面读取 GPU 样本，分析窗不会自动跟随该像素。

### 体积盘和视频导出

在 Disk and radiation 展开 Volume transfer，调整 H / R 和 Opacity，勾选 Light travel time。Opacity 科学视图显示沿视线累计的不透明度。其余科学视图使用薄盘诊断。可从 Video export 选择分辨率、帧率、时长、采样和镜头，点击 Export MP4。后台任务独立使用开始时的参数快照，单击 Cancel export 或关闭程序会取消尚未完成的任务。桌面导出为无声 MP4，命令行可以添加配乐。

### 命令行与复现

所有下列命令从 black-hole-renderer 内运行。普通交互只需 run.sh。除独立 Python 验证外，隐藏窗口测试也要求可用的 DISPLAY。

```bash
bash scripts/build.sh Debug
bash scripts/test.sh
bash scripts/test.sh Debug
bash scripts/validate.sh
bash scripts/smoke.sh
bash scripts/run.sh --gallery
bash scripts/run.sh --offline
bash scripts/video.sh
bash scripts/benchmark.sh
bash scripts/run.sh --stress
bash scripts/cuda.sh --check
bash scripts/test.sh CUDA
bash scripts/cuda.sh
```

- test.sh 执行计算、CPU、实际图像和 CPU/GPU 交叉验证。smoke.sh 重新拍摄可见窗口及科学面板。gallery 和 offline 重新生成固定文件名的示例图。offline 读取保存的预设或使用默认值。
- video.sh 使用流式编码，无参数时保持旧的 720p 环绕短片命令，并重写 outputs/orbit.mp4。带参数时默认拒绝覆盖，详见 [Phase 7 操作与验收](docs/PHASE7.md)。
- benchmark.sh 重新生成史瓦西性能表。使用 `.venv/bin/python scripts/stress.py` 对已编译的 Release 和 CUDA 执行三分钟并发压力测试。
- cuda.sh 使用已安装的 CUDA Toolkit，单独构建 build/CUDA，目标架构 SM 89。CUDA 负责几何及体积辐射，GLSL 负责天空、薄盘颜色和后处理。无 CUDA 时可直接构建主程序。

[物理模型](docs/PHYSICS.md) · [验证与误差](docs/VALIDATION.md) · [性能实测](docs/PERFORMANCE.md) · [架构与许可证](docs/ARCHITECTURE.md) · [阶段结果及限制](docs/ROADMAP.md)
