import sys
import pandas as pd
import matplotlib.pyplot as plt

filename = "output_1000000.csv"

if len(sys.argv) >= 2:
    filename = sys.argv[1]

df = pd.read_csv(filename)

plt.figure(figsize=(10, 5))
plt.plot(df["position"], df["temperature"])

plt.xlabel("Position")
plt.ylabel("Temperature")
plt.title(f"1D Heat Diffusion Result - {filename}")
plt.grid(True)

output_image = filename.replace(".csv", ".png")
plt.savefig(output_image, dpi=150)

print(f"Graph saved as {output_image}")
plt.show()
