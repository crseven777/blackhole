# 工程架构与依赖

## 生命周期

1. src/core/window 创建 GLFW 窗口和 OpenGL 4.5 Core 上下文，GLAD 经 glfwGetProcAddress 加载。src/core/state.hpp 保存参数默认值，src/camera 负责局部参考系、目标插值和配置存取。程序结束按面板、渲染器、窗口顺序析构，释放 GPU 对象时上下文有效。
2. src/renderer/compute 读取 GLSL、展开本地包含文件、记录编译和链接日志。失败时写入 .deps/failed.glsl，驱动报告的行号针对展开源码。src/renderer/probe 仅用于测试。每次派发向上取整至 8×8，边界线程提前返回。
3. src/renderer/render 调度 geodesic.comp 或 kerr.comp。标准几何阶段写两张 RGBA32F 纹理，第一张记录天空方向或交点 xy、λ 和结果码，第二张记录步数、残差、b 和末角或 Kerr 接收因子。0 超限、1 捕获、2 逃逸、3 以上为盘面穿越序号加 2。超限计数器占 4 字节。体积路径在几何阶段积分发射和吸收，第二张纹理存储线性 RGB 与透射率。启用光行时的薄盘路径在第二张纹理第四通道保存发射延迟。
4. 几何缓存只在观察者、视线、投影、分辨率、盘面边界和积分设置等完全一致时有效。缓存命中仍逐帧计算动画和辐射。体积路径和离线多采样禁止复用。选择直接积分可重算完整结果。
5. shade.comp 计算天空、盘面辐射或科学图，写 HDR 浮点纹理。对多样本先平均线性亮度，再由多级 Mip 估计辉光。post.comp 进行色调映射、边缘混合抗锯齿和显示变换，写 RGBA8。ImGui 官方 GL 后端绘制全屏纹理和界面。显存可见性由 texture fetch、image access、texture update 和 buffer update 屏障保证。
6. 正常帧不下载图像。科学模式读取超限计数，单击额外取两个像素。只有测试、截图和编码才读取完整图像。GPU 计时使用 8 个延迟查询，基准模式同步获取。未获取可靠的逐进程显存计数，因此不显示该项。
7. 可选 cuda_backend.cu 使用 CUDA / GL 互操作，16×8 线程块求光线与体积辐射并在设备端复制到 GL 纹理。CPU 仅读回计数。CUDA 在上下文内复用注册和设备缓冲，仅尺寸变化时重新注册，删除纹理前解除注册。shaders/transport.glsl 同时供 NVCC 与 GLSL 编译，处理 Kerr、延迟发射和体积传输。呈现和后处理使用 GL。
8. simulation/photon_orbits.py 独立于 GL。validate_geodesics.py 负责参考验证，compare_gpu.py 传入相同初值至实际 GLSL 求解器。src/physics/trajectory.hpp 是交互分析窗的双精度积分器。src/renderer/jobs.cpp 包含回归测试、离线渲染、性能采样和视频任务。

## 本地依赖

| 依赖 | 用途与来源 | 许可证 |
|---|---|---|
| GLFW 3.3.6 | [Ubuntu Jammy amd64](https://packages.ubuntu.com/jammy/libglfw3)，窗口和输入 | zlib/libpng |
| GLM 0.9.9.8 | [Ubuntu Jammy](https://packages.ubuntu.com/jammy/libglm-dev)，向量运算 | Expat（MIT），见包内声明 |
| Dear ImGui 1.91.9b | [上游标签](https://github.com/ocornut/imgui/tree/v1.91.9b)，界面及官方 GLFW/OpenGL3 后端 | MIT |
| GLAD 2.0.8 | [生成器](https://github.com/Dav1dde/glad)，使用随包规范生成 OpenGL 4.5 Core 加载器 | 生成器 MIT，生成文件和 Khronos 头按各文件声明 |
| stb_image_write | [固定提交](https://github.com/nothings/stb/blob/f0569113c93ad095470c54bf34a17b36646bbbb5/stb_image_write.h)，PNG 编码 | MIT 或公有领域 |

第三方库保留在 .deps 目录，许可证可查 .deps/usr/share/doc、.deps/imgui-1.91.9b/LICENSE.txt 和生成文件头。本次 Python 使用 3.13，NumPy 2.5.5、SciPy 1.18.1、Matplotlib 3.11.2。requirements.txt 允许兼容 Ubuntu 22.04 自带 Python 3.10 的较早版本，未在该版本实测。未打包第三方资源或外部星图。

## 影片导出

src/ui/export.cpp 使用 posix_spawn 启动独立导出进程，参数快照与进度文件置于 .deps。scripts/export.py 通过子进程管道把 --video 产生的 RGBA 帧交给 FFmpeg，ffprobe 校验尺寸、帧数与指定的音轨，再在同一文件系统内发布成片。每个任务拥有独立临时目录。取消或异常退出时终止子进程并撤销临时输出。
