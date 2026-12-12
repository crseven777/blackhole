# Phase 7 正式版 · Event Horizon 1.1

[体积盘成片](../outputs/Event-Horizon-Plasma.mp4) · [原薄盘成片](../outputs/Event-Horizon.mp4) · [科学面板](../outputs/screenshots/science.png)

## 操作

- Camera 中的 Spin a/M 允许 −0.998 至 +0.998。盘物质沿正方位角方向运动，正值顺行，负值逆行。修改自旋时内缘跟随 ISCO。Zero spin 回到史瓦西几何。
- 科学模式的 Orbit analysis 以当前自旋绘制赤道面轨迹。Lz/E 的正负指定入射角动量方向。Reverse 反转该方向，Capture 与 Escape 分别设置距对应临界值 0.0001 M 的样本。参考圆分别为外视界、该方向的圆光轨与盘的 ISCO。轨迹从无穷远入射，不是鼠标所指像素的光路。若关闭透镜，轨迹窗仍给出所选自旋下的相对论参考结果。
- Disk and radiation 中打开 Volume transfer 后设置 H / R 和 Opacity。前者控制相对厚度，后者是灰吸收系数的尺度。选择 Opacity 科学视图，单击画面可读剩余透射率及累计不透明度。其他诊断使用薄盘，返回 Cinema 后恢复体积盘。
- Light travel time 用每条光路的坐标时间延迟回溯发射状态。薄盘缓存只保存几何和延迟。体积盘每帧重新积分。轨道速度、重力红移、多普勒与增亮见[物理文档](PHYSICS.md)。
- 默认后端为 GLSL。执行 `bash scripts/cuda.sh` 使用 CUDA，需要已安装兼容的工具链和能与 OpenGL 共享纹理的 NVIDIA GPU。当前构建目标为 SM 89。后端名称出现在面板顶部。CUDA 下实际运行 Kerr 和史瓦西几何及体积传输，天空采样、薄盘着色、后处理与呈现继续由 OpenGL 完成。
- Video export 将当前参数快照交给独立渲染进程。支持 720p、1080p、2560×1072、3840×1608、3840×2160，12 至 60 FPS 和 1、4、9、16 个子像素样本。选择 fixed 固定机位、orbit 环绕或 approach 推进。导出使用独立时钟，暂停预览不会暂停导出。点击 Cancel export 取消，关闭主窗口也会取消。路径显示在面板，文件名为 outputs/shot-时间戳.mp4。

## 复现本轮影片

使用与原片相同的推进镜头和原创配乐。体积盘参数为 a/M=0.58、H/R=0.012、吸收尺度 0.19、峰值温度 7250 K。打开了光行时和胶片调色。片长 18 秒，每秒 24 帧，2560×1072，单样本。已检查 432 帧和音轨时长，并用 FFmpeg 全片解码。下列命令另存副本，避免替换现有成片。

```bash
bash scripts/cuda.sh --check
.venv/bin/python simulation/score.py
bash scripts/video.sh --cuda --path plasma --size 2560x1072 --seconds 18 \
  --fps 24 --samples 1 --audio .deps/score.wav --output outputs/plasma-copy.mp4
```

使用 GLSL 时省略 --cuda。使用自定义设置可先在窗口保存预设，再运行以下命令。

```bash
bash scripts/video.sh --preset outputs/session.txt --path orbit \
  --size 1920x1080 --seconds 10 --fps 30 --samples 4 --output outputs/my-orbit.mp4
```

输出限定在 outputs 内。带参数的调用默认拒绝覆盖，显式使用 --replace 才会替换。--audio 可接受 FFmpeg 可解码的本地音频，较短时补静音、较长时按视频时长裁切。--time 为初始几何时刻。独立固定机位或环绕使用预设或基础史瓦西参数；approach 使用影片镜头。plasma 另设体积参数。无参数运行 scripts/video.sh 保留旧轨道示例的默认路径。全片流式编码，校验后再发布。

## 复现实测

```bash
bash scripts/build.sh
bash scripts/build.sh Debug
bash scripts/cuda.sh --check
bash scripts/test.sh Release
bash scripts/test.sh Debug
bash scripts/test.sh CUDA
.venv/bin/python scripts/stress.py
```

本机为 Ubuntu 22.04.5、RTX 4060 Laptop GPU、驱动 580.196.07、CUDA 12.4。Release 与 Debug 各 7 项通过，CUDA 构建 9 项通过。CUDA 套件增加 CUDA 采样和两种后端的定量比较。验证了参数快照导出、FFmpeg 编码、成片校验和中途取消。新增赤道轨迹窗后，又分别对 Release、Debug、CUDA 构建和 CUDA 实际执行路径重跑 --check。在 |a|=0.998 的近临界赤道面轨迹上，最初 16384 步不足。现用 65536 步上限和角度自适应，只对绘图点抽稀。五档自旋、两种角动量方向的临界两侧均通过。

### 独立参考与误差

[原始报告](../outputs/validation/transport-both.json) · [GLSL 样本](../outputs/validation/glsl-rays.csv) · [CUDA 样本](../outputs/validation/cuda-rays.csv)

simulation/validate_transport.py 采用 SciPy DOP853 双精度积分 θ、pθ 和 φ。GPU 使用单位球方向与拖曳角。R=48 M，FOV=32°，161×101 图像，5 个自旋、3 个仰角、14 个采样方向，分别开启和关闭薄盘，共 420 个样本。对照终点、交点阶数、逃逸方向、盘面位置、角动量和到达发射点的时间。无穷远和视界的坐标时间不用于误差统计。

|指标|GLSL|CUDA|验收上限|
|---|---:|---:|---:|
|分类或交点阶数错误|0|0|0|
|天空方向最大弦长误差|6.706e-5|5.769e-5|0.002|
|盘面 (x,y,λ) 最大向量误差 / M|1.773e-4|1.567e-4|0.01|
|最大传播延迟误差 / M|1.827e-4|1.779e-4|0.01|
|最大归一化残差|2.730e-5|3.077e-5|0.001|
|透射率倍增关系最大误差|5.842e-6|5.842e-6|0.0001|

体积测试使用 4 个自旋、3 个步长、3 个吸收尺度、128 个像素。验证零吸收时无介质发射、透射率为 1、吸收系数翻倍时 T(2κ)≈T(κ)²。步长从 0.028 缩至 0.014 和 0.007，两后端相邻层级的平均绝对差分别约 0.00177、0.00138。此项是离散细化检查，不能证明所有场景的收敛阶。1280×720 截图比较的平均 RGB 差异为薄盘 0.00118、体积盘 0.00051 个 8 位色阶。完整图像见 [GLSL](../outputs/validation/glsl-volume.png) 和 [CUDA](../outputs/validation/cuda-volume.png)。

### 稳定性

第一次并发测试写完两份 180 秒数据，但外层 shell 收到终止信号。改用 scripts/stress.py 分别等待两个进程并核对返回码后，完整重测。两个进程各运行 180 秒，切换分辨率、正负自旋、视线、薄盘、体积和不透明度模式，均正常退出。GLSL 22086 帧，进程 RSS 峰值 130364 KiB；CUDA 15742 帧，峰值 228968 KiB。每两秒记录的超限比例均为零。两进程共享显卡，这些帧数不用于速度排名。

[运行摘要](../outputs/validation/stress-summary.json) · [GLSL 时序](../outputs/validation/glsl-stress.csv) · [CUDA 时序](../outputs/validation/cuda-stress.csv)

## 适用范围

这是实时科学可视化模型。密度和温度为参数化流场，采用灰吸收与三个代表波长的热发射，未求解 GRMHD、散射、偏振或完整光谱。胶片调色影响观感。FP32 极近临界偏差仍需关注。三分钟压力测试不等于多小时显存泄漏排查。未在其他 GPU 架构或系统上验收。
