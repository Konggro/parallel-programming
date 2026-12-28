
import pandas as pd
import matplotlib.pyplot as plt

df = pd.read_csv("results.csv")

serial_time = df[
    df["impl"] == "serial"
]["elapsed_ms"].values[0]

df["speedup"] = serial_time / df["elapsed_ms"]

plt.plot(
    df["threads"],
    df["speedup"],
    marker='o'
)

plt.xlabel("Threads")
plt.ylabel("Speedup")
plt.title("Parallel Speedup")

plt.grid(True)

plt.show()
