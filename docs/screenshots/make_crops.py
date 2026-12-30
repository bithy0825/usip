# pyright: reportMissingImports=false
"""从全窗口截图裁剪局部控件图,输出到 docs/screenshots/crop/。"""
from pathlib import Path

from PIL import Image  # type: ignore

SRC = Path(__file__).parent
OUT = SRC / "crop"
OUT.mkdir(exist_ok=True)

# (源文件, 输出名, left, top, right, bottom)
CROPS = [
    # 启动空窗口(1443x931)
    ("软件启动后的整体截图.png", "menubar.png", 0, 28, 260, 64),
    ("软件启动后的整体截图.png", "top_toolbar.png", 0, 62, 1443, 100),
    ("软件启动后的整体截图.png", "options_toolbar.png", 0, 100, 1443, 140),
    ("软件启动后的整体截图.png", "side_toolbar.png", 0, 100, 42, 330),
    ("软件启动后的整体截图.png", "dock_file_empty.png", 795, 138, 1443, 398),
    ("软件启动后的整体截图.png", "dock_info_empty.png", 798, 395, 1443, 598),
    ("软件启动后的整体截图.png", "dock_hist_empty.png", 798, 592, 1443, 905),
    # 伪彩色渲染(含数据)
    ("打开测试文件伪彩色渲染截图.png", "dock_file_data.png", 798, 138, 1443, 398),
    ("打开测试文件伪彩色渲染截图.png", "dock_hist_data.png", 798, 592, 1443, 905),
    ("打开测试文件伪彩色渲染截图.png", "statusbar_gray.png", 1150, 900, 1443, 931),
    # 矩形框选(Info 面板有选区统计行)
    ("打开测试文件添加一个矩形框选后的截图.png", "dock_info_roi.png", 798, 395, 1443, 598),
    # slider 状态栏(主/副灰度 S/C)
    ("slider操作截图.png", "statusbar_sc.png", 1150, 900, 1443, 931),
    # slider 底部滑条
    ("slider操作截图.png", "slider_bar.png", 250, 855, 700, 910),
    # 测量选项条(字体大小/线宽/线颜色)
    ("测量操作截图.png", "measure_options.png", 280, 100, 720, 140),
]

for src_name, out_name, left, top, right, bottom in CROPS:
    img = Image.open(SRC / src_name)
    img.crop((left, top, right, bottom)).save(OUT / out_name)
    print(f"{out_name}: {right - left}x{bottom - top}")
