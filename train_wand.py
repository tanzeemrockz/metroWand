import numpy as np
from sklearn.neural_network import MLPClassifier
from sklearn.model_selection import train_test_split

SPELLS = [
    "LUMOS",
    "EXPELLIARMUS",
    "ALOHOMORA",
    "OCULUS_REPARO",
    "WINGARDIUM_LEVIOSA",
    "AVADA_KEDAVRA",
]

STEPS = 10
AXES = 6  # ax, ay, az, gx, gy, gz
SAMPLES_PER_SPELL = 250


def generate_gesture(spell_idx: int) -> np.ndarray:
    t = np.linspace(0, 1, STEPS)
    g = np.zeros((STEPS, AXES))

    if spell_idx == 0:  # LUMOS: sharp upward flick (+Z)
        g[:, 2] = 9.8 + 14.0 * np.exp(-((t - 0.5) ** 2) / 0.04)
        g[:, 3] = 2.5 * np.sin(np.pi * t)
    elif spell_idx == 1:  # EXPELLIARMUS: sharp right flick (+X)
        g[:, 0] = 16.0 * np.exp(-((t - 0.45) ** 2) / 0.03)
        g[:, 2] = 9.8
        g[:, 5] = -3.0 * np.sin(np.pi * t)
    elif spell_idx == 2:  # ALOHOMORA: circle (X/Y sine/cosine + gyro Z)
        g[:, 0] = 8.0 * np.cos(2 * np.pi * t)
        g[:, 1] = 8.0 * np.sin(2 * np.pi * t)
        g[:, 2] = 9.8
        g[:, 5] = 3.5
    elif spell_idx == 3:  # OCULUS_REPARO: gentle back-and-forth (-Y/+Y)
        g[:, 1] = -10.0 * np.sin(2 * np.pi * t)
        g[:, 2] = 9.8
        g[:, 4] = 2.0 * np.cos(2 * np.pi * t)
    elif spell_idx == 4:  # WINGARDIUM_LEVIOSA: swish & flick
        g[:, 0] = 6.0 * np.sin(np.pi * t)
        g[:, 2] = 9.8 + 10.0 * (t > 0.65)
        g[:, 4] = 3.0 * (t > 0.6)
    elif spell_idx == 5:  # AVADA_KEDAVRA: sharp forward thrust (+Y) + twist
        g[:, 1] = 18.0 * np.exp(-((t - 0.5) ** 2) / 0.03)
        g[:, 2] = 9.8
        g[:, 4] = 4.0 * np.sin(2 * np.pi * t)

    # Add realistic hand jitter / noise
    g += np.random.normal(0, 0.8, size=g.shape)
    return g.flatten()


X, y = [], []
for idx in range(len(SPELLS)):
    for _ in range(SAMPLES_PER_SPELL):
        X.append(generate_gesture(idx))
        y.append(idx)

X = np.array(X, dtype=np.float32)
y = np.array(y, dtype=np.int32)

X_train, X_test, y_train, y_test = train_test_split(X, y, test_size=0.2, random_state=42)

clf = MLPClassifier(hidden_layer_sizes=(24,), activation="relu", max_iter=400, random_state=42)
clf.fit(X_train, y_train)
acc = clf.score(X_test, y_test)
print(f"TinyML Test Accuracy: {acc * 100:.1f}%")

W1, W2 = clf.coefs_
b1, b2 = clf.intercepts_


def fmt_1d(arr):
    return ", ".join(f"{v:.5f}f" for v in arr)


def fmt_2d(arr):
    return ",\n  ".join("{" + fmt_1d(row) + "}" for row in arr)


header = f"""#pragma once
// Auto-generated TinyML gesture classifier for metroWand
// Architecture: {X.shape[1]} -> {W1.shape[1]} (ReLU) -> {W2.shape[1]} (argmax)

static const char* SPELL_NAMES[{len(SPELLS)}] = {{
  {", ".join(f'"{s}"' for s in SPELLS)}
}};

static const float W1[{W1.shape[0]}][{W1.shape[1]}] = {{
  {fmt_2d(W1)}
}};

static const float BIAS1[{b1.shape[0]}] = {{ {fmt_1d(b1)} }};

static const float W2[{W2.shape[0]}][{W2.shape[1]}] = {{
  {fmt_2d(W2)}
}};

static const float BIAS2[{b2.shape[0]}] = {{ {fmt_1d(b2)} }};

inline int predictSpell(const float input[{X.shape[1]}]) {{
  float hidden[{W1.shape[1]}];
  for (int j = 0; j < {W1.shape[1]}; j++) {{
    float sum = BIAS1[j];
    for (int i = 0; i < {X.shape[1]}; i++) {{
      sum += input[i] * W1[i][j];
    }}
    hidden[j] = sum > 0.0f ? sum : 0.0f; // ReLU
  }}

  int bestIdx = 0;
  float bestScore = -1e9f;
  for (int k = 0; k < {W2.shape[1]}; k++) {{
    float sum = BIAS2[k];
    for (int j = 0; j < {W1.shape[1]}; j++) {{
      sum += hidden[j] * W2[j][k];
    }}
    if (sum > bestScore) {{
      bestScore = sum;
      bestIdx = k;
    }}
  }}
  return bestIdx;
}}
"""

with open("include/wand_model.h", "w") as f:
    f.write(header)

print("Exported include/wand_model.h!")
