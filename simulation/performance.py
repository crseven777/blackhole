"""Turn raw synchronized GPU timings into a reproducible benchmark table."""
from pathlib import Path
import numpy as np

root=Path(__file__).resolve().parents[1]
raw=np.genfromtxt(root/'outputs/benchmarks/timings.csv',delimiter=',',names=True)
assert len(raw)==600
text="""# RTX 4060 Laptop GPU 性能实测

Ubuntu 22.04.5，NVIDIA 580.196.07，OpenGL 4.5，Release。默认 48 M、仰角 5°，固定机位，盘面持续动画。每组预热 5 帧，采样 30 帧。GL_TIME_ELAPSED 包含几何、着色、Mip 与后处理。为逐帧配对，测试同步等待 GPU 并在直接积分时读回 4 字节计数。交互模式使用八槽延迟查询。CPU 墙钟耗时包括等待，不含窗口交换、UI 和 PNG 编码。吞吐率按总帧数除以总用时计算，不能视作显示器实际刷新率。

缓存复用完全相同光线的交点与诊断量；运动相机使用直接积分。缓存并未降低测地线精度。每组末列为同一步长相对直接积分的吞吐倍率。全部时间单位为 ms。

|垂直分辨率|步长|路径|帧/秒|平均|GPU|P50|P95|P99|超限峰值 %|倍率|
|---:|---:|---|---:|---:|---:|---:|---:|---:|---:|---:|
"""
for h in np.unique(raw['height']):
    for step in [.035,.015]:
        for reuse in [0,1]:
            a=raw[(raw['height']==h)&(raw['h']==step)&(raw['cached']==reuse)]
            assert len(a)==30
            avg=a['ms'].mean()
            if not reuse:
                base=avg
            p=np.percentile(a['ms'],[50,95,99])
            text+=f"|{int(h)}|{step}|{'缓存' if reuse else '直接'}|{1000/avg:.1f}|{avg:.3f}|{a['gpu_ms'].mean():.3f}|{p[0]:.3f}|{p[1]:.3f}|{p[2]:.3f}|{a['unresolved_pct'].max():.6f}|{base/avg:.2f}×|\n"
text+="""
[原始帧数据](../outputs/benchmarks/timings.csv) · [独立误差检查](VALIDATION.md)

复现用 `bash scripts/run.sh --benchmark` 后执行 `.venv/bin/python simulation/performance.py`。测试仅针对史瓦西薄盘。4K 表格为单样本，不含离线四重采样。短测受 GPU 温度、供电和桌面负载影响。
"""
(root/'docs/PERFORMANCE.md').write_text(text)
