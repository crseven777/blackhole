# Event Horizon — 桌面端相对论黑洞渲染器

基于 C++17 与 OpenGL 4.5（支持可选 CUDA 后端）的实时黑洞渲染应用。程序在 GPU 上从观察者相机逐像素反向追踪零测地线，实时渲染史瓦西与自旋 Kerr 黑洞的引力透镜、光子环、吸积盘多普勒效应、体积辐射传输及光行时延迟，并提供用于检验光线物理量的科学诊断模式与 MP4 视频导出功能。

![体积吸积盘渲染效果](outputs/screenshots/plasma.png)

**[播放体积盘成片](outputs/Event-Horizon-Plasma.mp4)** · **[播放宽银幕薄盘成片](outputs/Event-Horizon.mp4)**（[轻量版](outputs/Event-Horizon-HD.mp4)）

![宽银幕薄盘渲染效果](outputs/screenshots/film.png)

更多示例：[4K 渲染图](outputs/screenshots/offline.png) · [环绕短片](outputs/orbit.mp4) · [桌面界面](outputs/screenshots/desktop.png) · [Kerr 自旋示例](outputs/screenshots/kerr.png) · [体积盘截图](outputs/screenshots/volume.png)

---

## 安装与运行

### 环境要求

- Ubuntu 22.04 amd64，带 X11 图形会话与支持 OpenGL 4.5 Core 的显卡驱动
- 基础工具：`gcc`、`cmake`（3.22+）、`curl`、`dpkg`、`python3-venv`

如果缺少构建工具，可先安装：

```bash
sudo apt install build-essential cmake curl python3-venv
```

### 构建与启动

在 `black-hole-renderer` 目录下执行：

```bash
bash scripts/setup.sh   # 下载 GLFW、GLM、ImGui 等依赖到 .deps，并创建 .venv
bash scripts/build.sh   # 编译 Release 版本
bash scripts/run.sh     # 启动桌面应用
```

- **NVIDIA 独显调度**：检测到 `/dev/nvidia0` 时，`run.sh` 默认通过 PRIME 使用 NVIDIA GPU；如需交由系统默认显卡处理，可运行 `PRIME=0 bash scripts/run.sh`。
- **CUDA 后端**：如果本机已安装 CUDA Toolkit（当前配置目标架构为 `SM 89`），可执行 `bash scripts/cuda.sh` 构建并运行 CUDA 几何与体积传输路径。

---

## 操作与功能

### 快捷键与鼠标

| 操作 | 功能 |
|---|---|
| 鼠标左键拖动 / 滚轮 | 旋转视角 / 调整视野（FOV） |
| `W` `A` `S` `D`、`Q`/`E`、`Shift` | 环绕模式下调整距离与角度；飞行模式下前后、侧移、升降（`Shift` 加速） |
| `F` / `R` | 切换自由飞行模式 / 重置为默认相机 |
| `H` / `Space` / `Esc` | 隐藏界面 / 暂停吸积盘时钟 / 退出程序 |
| `F9` | 预览 18 秒无界面宽银幕推进镜头 |
| `F12`（或面板 `PNG` 按钮） | 按当前分辨率导出无界面 PNG |
| `4K 4 spp` 按钮 | 在当前机位以 16:9 渲染 4K 4× 超采样 PNG |
| `Save preset` / `Load preset` | 保存或载入参数与机位到 `outputs/session.txt` |

### 参数面板

- **Camera（黑洞与机位）**：调整观测距离、仰角、滚转角、黑洞质量以及自旋 `Spin (a/M)`。自旋范围支持 `−0.998` 到 `+0.998`（`0` 为无自旋的史瓦西黑洞，负值代表黑洞与吸积盘反向旋转），盘内缘会自动跟随最内稳定圆轨道（ISCO）变化。
- **Disk and radiation（吸积盘与辐射）**：调节盘面温度、亮度以及多普勒效应等物理开关。展开 `Volume transfer` 可启用有一定厚度的体积吸积盘，调节盘厚度 `H / R`、不透明度 `Opacity`，并可勾选 `Light travel time` 模拟光线传播时间延迟。
- **Rendering（画质与调色）**：提供 `540p` 到 `2160p` 五档分辨率与采样倍率调整。程序默认启用电影感调色（`Film print`）；如果想观察未经调色的物理基准亮度，在面板中关闭 `Film print` 并将 `Spin` 设为 `0`、亮度调回 `1.35` 即可。

---

## 科学分析模式

除了实时渲染画面，软件还内置了面向物理调试和观察的诊断视图：

![科学视图与轨迹分析](outputs/screenshots/science.png)

- **诊断视图**：在右侧 `Cinema` 下拉菜单中，可切换查看捕获/逃逸区域、积分步数、频移因子、光线穿过盘面的交点阶数、守恒残差和碰撞参数；启用体积盘时还可查看累计不透明度（`Opacity`）。
- **像素探针**：在画面上**单击左键**，面板会显示该像素对应光线的分类与数值细节。
- **赤道轨道分析（Orbit analysis）**：在独立窗口中求解当前自旋下的赤道面入射光线轨迹。拖动角动量参数 `Lz/E` 或点击 `Capture` / `Escape`，可以直观对比临界轨道两侧光线被捕获和逃逸的差异。
- **典型对比图**：关闭吸积盘可直接观察[捕获阴影区](outputs/screenshots/sky2.png)与[背景网格的引力透镜畸变](outputs/screenshots/sky1.png)，也可对比[关闭频移](outputs/screenshots/no-shift.png)、[平直时空无透镜](outputs/screenshots/flat.png)和[高仰角俯视](outputs/screenshots/high.png)的效果。

---

## 视频与成片导出

- **界面内导出**：在 `Video export` 面板中选择分辨率、帧率、时长、采样数以及运镜路径（固定机位 `fixed`、环绕 `orbit` 或推进 `approach`），点击 `Export MP4` 即可在后台导出无声 MP4 到 `outputs/`。
- **命令行渲染成片**：安装有带 `libx264` 和 `AAC` 的 `ffmpeg` 时，可运行以下脚本：
  - `bash scripts/film.sh`：重新编译并渲染 4K 宽银幕薄盘成片 `outputs/Event-Horizon.mp4`，并自动调用 `simulation/score.py` 合成配乐。
  - `bash scripts/mix.sh`：利用已渲染的视频流 `.deps/picture.mp4` 重新混音输出成片，无需重新运行 GPU 渲染。
  - 更多命令行自定义导出参数（包括体积盘成片的完整渲染命令）见 [Phase 7 使用指南](docs/PHASE7.md)。

---

## 测试与开发脚本

以下命令均在 `black-hole-renderer` 目录下运行（涉及图形渲染的测试需要可用的 `DISPLAY`）：

```bash
bash scripts/build.sh Debug          # 编译 Debug 版本
bash scripts/test.sh                 # 运行单元测试与 CPU/GPU 交叉校验（支持 Debug / CUDA 参数）
bash scripts/validate.sh             # 与独立双精度求解器进行数值精度对照
bash scripts/smoke.sh                # 桌面窗口与科学面板截图冒烟测试
bash scripts/run.sh --gallery        # 重新生成系列对比截图
bash scripts/run.sh --offline        # 读取预设或默认值进行离线渲染
bash scripts/video.sh                # 渲染默认 720p 环绕短片 outputs/orbit.mp4
bash scripts/benchmark.sh            # 生成性能基准数据
.venv/bin/python scripts/stress.py   # 运行 3 分钟稳定性与并发压力测试
bash scripts/cuda.sh --check         # 检查并验证 CUDA 后端输出
```

---

## 相关文档

- [物理模型与方程](docs/PHYSICS.md)
- [数值验证与误差报告](docs/VALIDATION.md)
- [性能实测数据](docs/PERFORMANCE.md)
- [程序架构与第三方依赖](docs/ARCHITECTURE.md)
- [Phase 7 功能指南与参数说明](docs/PHASE7.md)
- [开发阶段记录与已知边界](docs/ROADMAP.md)
