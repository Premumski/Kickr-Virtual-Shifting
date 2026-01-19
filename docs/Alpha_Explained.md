
# What is the function of `alpha` in the calculations?

Virtual Shifting on a CPS-only Wahoo KICKR is not about simulating a real drivetrain.  
It is about **making resistance changes feel like shifting gears on a real bike**.

The parameter `alpha` is the key to achieving that natural feeling.

This document explains *what `alpha` does*, *why it exists*, and *how to choose a good value*—in practical, rider-focused terms.

---

## 1. The short version

`alpha` controls **how strongly a virtual gear change affects resistance**.

- Higher `alpha` → sharper, more aggressive gear changes  
- Lower `alpha` → smoother, more forgiving gear changes  

It does *not* represent a physical quantity.  
It represents **human perception**.

---

## 2. Where `alpha` appears in the math

At the heart of Virtual Shifting, the road grade coming from Zwift is modified like this:

```text
gearFactor = (gearRatio / referenceGear) ^ alpha
effectiveGrade = realGrade × gearFactor × difficulty
```

Only the **effective grade** is sent to the Wahoo trainer.

The trainer then does what it always does best:
+ Manage torque
+ Handle inertia
+ Stabilize resistance

No cadence, no speed, no drivetrain simulation required.

---

## 3. Why linear scaling feels wrong

If `alpha = 1.0`, the calculation becomes linear:

```text
gearFactor = gearRatio / referenceGear
``` 

In practice, this feels:<br>
+ Abrupt
+ Digital
+ Too aggressive on climbs
+ Too flat on small gear changes

That is because humans do not perceive effort linearly.

---

## 4. Why a power-law curve feels right

Using an exponent (`alpha < 1.0`) compresses the response:

Why a power-law curve feels natural

Applying an exponent to the gear ratio:
+ Softens large gear jumps
+ Preserves noticeable differences between gears
+ Produces a progression similar to a real cassette

This mirrors:
+ Logarithmic cassette spacing
+ Muscle recruitment behavior
+ Real-world riding experience

**Recommended values**

| Alpha | Feel |
|------:|------|
| 1.0 | Linear, harsh |
| 0.9 | Sharp, race-oriented |
| **0.8** | **Natural, cassette-like (recommended)** |
| 0.7 | Softer, forgiving |
| 0.6 | Very smooth, ERG-like |

If only one default value is chosen, **`alpha = 0.8`** is the safest and most broadly accepted choice for Virtual Shifting.

## 5. How to tune alpha
1. Use a steady climb (≈ 6–8%)
2. Disable ERG mode
3. Set Zwift difficulty to 100%
4. Shift through gears slowly

Guidelines:
+ Shifts feel too strong → lower alpha
+ Gears feel too similar → raise alpha
+ Adjust in small steps (±0.05).

## 6. Key takeaway
`alpha` is the parameter that turns Virtual Shifting from a mathematical transformation into a **natural riding experience**.

It ensures compatibility with Wahoo CPS physics while preserving the intuitive feel of real-world gear changes.
