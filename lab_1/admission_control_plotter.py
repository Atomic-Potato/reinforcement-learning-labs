# execution command:
# python3 admission_control_plotter.py

import numpy as np
import pandas as pd
import matplotlib.pyplot as plt

p = np.array([1/3, 1/12, 1/4, 1/3])
c = 0.5
N = 4

def apply_optimal_policy(alpha):
    k = int(np.floor(alpha))
    frac = alpha - k
    mu = np.zeros(N)
    for j in range(1, N + 1):
        if j <= k:
            mu[j - 1] = 1.0
        elif j == k + 1:
            mu[j - 1] = frac
    return mu

def h(alpha):
    return c - np.dot(p, apply_optimal_policy(alpha))

csv = pd.read_csv("ode_data.csv")

# Integrate ODE starting from the same initial alpha as the simulation
alpha_0 = csv["alpha"].iloc[0]
max_time = csv["time_t"].iloc[-1]
delta_time = 0.005  # Difference between each time step
time_grid = np.arange(0.0, max_time + delta_time, delta_time)
alpha_ode = np.empty_like(time_grid)
alpha = alpha_0

for i, _ in enumerate(time_grid):
    alpha_ode[i] = alpha
    alpha = np.clip(alpha + delta_time * h(alpha), 0.0, N)

plt.figure(figsize=(8, 4.5))
plt.plot(csv["time_t"], csv["alpha"], label="RM sample path (C)", alpha=0.65)

if "polyak_alpha" in csv.columns:
    plt.plot(csv["time_t"], csv["polyak_alpha"], linewidth=2, label="Polyak–Ruppert average")

plt.plot(time_grid, alpha_ode, "k--", linewidth=2, label="ODE: dα/dt = h(α)")
plt.axhline(7/3, color="r", linestyle=":", label="Optimal α* = 7/3")
plt.xlabel("Algorithmic time t_n = Σ ε_k")
plt.ylabel("Threshold α")
plt.legend()
plt.grid(True, alpha=0.3)
plt.tight_layout()

plt.savefig("ode_comparison.png", dpi=300, bbox_inches="tight")
plt.close()
