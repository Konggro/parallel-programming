"""
results.csv файлыг уншиж Speedup болон Хугацааны график зурна
Гүйлгэх: python3 plot.py
"""

import matplotlib.pyplot as plt
import pandas as pd
import matplotlib as mpl

# ── Өгөгдөл уншина ──────────────────────────────────────────
df = pd.read_csv("results.csv")
methods = df['method']
times   = df['time_ms']
speedup = df['speedup']

colors = ['#e74c3c', '#3498db', '#2ecc71']  # Улаан, Цэнхэр, Ногоон

fig, (ax1, ax2) = plt.subplots(1, 2, figsize=(12, 5))
fig.suptitle('Параллел Нийлбэр Тооцоолох - Харьцуулалт\n(80 сая double элемент)',
             fontsize=14, fontweight='bold')

# ── График 1: Гүйцэтгэлийн хугацаа ─────────────────────────
bars1 = ax1.bar(methods, times, color=colors, edgecolor='black', linewidth=0.7)
ax1.set_title('Гүйцэтгэлийн хугацаа', fontsize=12)
ax1.set_ylabel('Хугацаа (миллисекунд)', fontsize=10)
ax1.set_xlabel('Арга', fontsize=10)

# Баганы дээр утгыг бичнэ
for bar, val in zip(bars1, times):
    ax1.text(bar.get_x() + bar.get_width()/2, bar.get_height() + 1,
             f'{val:.1f} ms', ha='center', va='bottom', fontsize=10, fontweight='bold')

ax1.set_ylim(0, max(times) * 1.2)
ax1.grid(axis='y', alpha=0.4, linestyle='--')

# ── График 2: Speedup ────────────────────────────────────────
bars2 = ax2.bar(methods, speedup, color=colors, edgecolor='black', linewidth=0.7)
ax2.set_title('Speedup (Цуваатай харьцуулсан хурд)', fontsize=12)
ax2.set_ylabel('Speedup (x дахин хурдан)', fontsize=10)
ax2.set_xlabel('Арга', fontsize=10)
ax2.axhline(y=1, color='gray', linestyle='--', alpha=0.7, label='Суурь (цуваа)')

# Баганы дээр утгыг бичнэ
for bar, val in zip(bars2, speedup):
    ax2.text(bar.get_x() + bar.get_width()/2, bar.get_height() + 0.05,
             f'{val:.2f}x', ha='center', va='bottom', fontsize=10, fontweight='bold')

ax2.set_ylim(0, max(speedup) * 1.2)
ax2.grid(axis='y', alpha=0.4, linestyle='--')
ax2.legend()

plt.tight_layout()
plt.savefig('speedup.png', dpi=150, bbox_inches='tight')
print("График хадгалагдлаа: speedup.png")
plt.show()