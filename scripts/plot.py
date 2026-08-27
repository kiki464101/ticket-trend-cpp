# -*- coding: utf-8 -*-
"""只做图表渲染：读取 C++ 输出的 CSV → dashboard.png（分析逻辑 100% 在 C++ 侧）"""
import csv
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib import font_manager

for f in (r"C:/Windows/Fonts/simhei.ttf", "/usr/share/fonts/opentype/noto/NotoSansCJK-Regular.ttc"):
    if __import__("os").path.exists(f):
        font_manager.fontManager.addfont(f)
        plt.rcParams["font.sans-serif"] = [font_manager.FontProperties(fname=f).get_name()]
        break
plt.rcParams["axes.unicode_minus"] = False

daily = list(csv.DictReader(open("output/daily.csv", encoding="utf-8")))
cat = list(csv.DictReader(open("output/category.csv", encoding="utf-8")))
dates = [r["date"] for r in daily]
counts = [int(r["count"]) for r in daily]
pct = [float(r["pct_change"]) if r["pct_change"] else 0.0 for r in daily]
cats = sorted({r["category"] for r in cat})
cat_total = [sum(int(r["count"]) for r in cat if r["category"] == c) for c in cats]
pivot = {c: {d: 0 for d in dates} for c in cats}
for r in cat:
    pivot[r["category"]][r["date"]] = int(r["count"])

fig, ax = plt.subplots(2, 2, figsize=(14, 10))
ax[0, 0].plot(dates, counts, marker="o", color="#2d6a9f")
ax[0, 0].set_title("日工单量趋势")
ax[0, 0].tick_params(axis="x", rotation=30)
ax[0, 1].pie(cat_total, labels=cats, autopct="%.1f%%")
ax[0, 1].set_title("类别占比")
ax[1, 0].bar(dates, pct, color="#c94f36")
ax[1, 0].set_title("日环比变化 (%)")
ax[1, 0].tick_params(axis="x", rotation=30)
im = ax[1, 1].imshow([[pivot[c][d] for d in dates] for c in cats],
                     cmap="YlOrRd", aspect="auto")
ax[1, 1].set_xticks(range(len(dates)))
ax[1, 1].set_xticklabels(dates, rotation=30)
ax[1, 1].set_yticks(range(len(cats)))
ax[1, 1].set_yticklabels(cats)
for i, c in enumerate(cats):
    for j, d in enumerate(dates):
        ax[1, 1].text(j, i, pivot[c][d], ha="center", va="center", fontsize=8)
ax[1, 1].set_title("类别 × 日期热力图")
fig.colorbar(im, ax=ax[1, 1])
plt.tight_layout()
plt.savefig("output/dashboard.png", dpi=120)
print("saved output/dashboard.png")
