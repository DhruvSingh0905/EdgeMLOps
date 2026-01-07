# System Architecture: Sentinel Edge AI

This architecture file (**ARCHITECTURE.md**) is designed as a high-level technical deep dive. It moves past the "what" and explains the "how," focusing on the engineering trade-offs that make the system production-grade.

---

## 1. Data Processing Pipeline

Sentinel utilizes a **Multithreaded Producer-Consumer Architecture** to handle high-frequency telemetry without jitter or data loss.

### Ingest Layer (Producer)
A dedicated UDP thread performs zero-copy reception of raw binary packets. It pushes data into a **Single-Producer/Single-Consumer (SPSC) Lock-Free Ring Buffer**.

### Inference Layer (Consumer)
Decoupled from the network, this thread pops packets, performs neural reconstruction via **ONNX Runtime**, and updates the statistical model.

### Visualization Layer
A low-priority thread samples the shared state at 20 Hz to render the CLI dashboard, ensuring UI overhead never impacts the data pipeline.

---

## 2. Neural Anomaly Detection

Instead of hardcoded safety limits, Sentinel employs an **Autoencoder-based Reconstruction Model**.

### The Bottleneck Principle
The model compresses 8 telemetry dimensions into a 3-dimensional latent space. This forces the network to learn the functional correlations between sensors  
(e.g., the relationship between *Engine RPM* and *Oil Pressure*).

### Reconstruction Error (MSE)

The system calculates the Mean Squared Error between the original sensor input $x$ and the neural reconstruction $x'$.

$$
MSE = \frac{1}{n} \sum_{i=1}^{n} (x_i - x'_i)^2
$$

### Feature Contribution
By analyzing the individual error of each neuron, the engine pinpoints the **Root Cause** feature — the sensor that deviated most from the learned physics.

---

## 3. Statistical Adaptation (Z-Score)

To handle the unique "noise floor" of different hardware, the system implements **Welford’s Online Algorithm** to maintain a running mean $\mu$ and variance $\sigma^2$ of the MSE.

### Dynamic Thresholding
Rather than a static limit, an alert is triggered when the current error exceeds a 6-Sigma threshold:

$$
Threshold = \mu + (6 \times \sigma)
$$

### Z-Score Quantification
Every alert is tagged with a Z-Score:

$$
Z = \frac{x - \mu}{\sigma}
$$

This provides a mathematical measure of how extreme the anomaly is relative to the baseline.

---

## 4. Smart Storage & Forensic Capture

To optimize edge storage (Phase 3), Sentinel uses a **Pre-Trigger Circular Buffer**.

- **Circular RAM Buffer:** The last 200 packets (~2–5 s of high-fidelity data) are kept in memory at all times.  
- **Incident Trigger:** When the AI identifies a physics violation, the system immediately flushes the Pre-Trigger Buffer + 5 s of Post-Trigger data to a CSV “Black Box” file.  
- **Data Reduction:** During nominal operation, high-frequency data is discarded, saving over 90% of disk I/O while ensuring every failure is captured with full context.

---

## 5. Protocol Specification (MIL-STD-1553/J1939 Inspiration)

The protocol uses a **Packed Binary Schema** to minimize overhead and match real-world tactical vehicle data links.

| **Field**      | **Type**                     | **Size** | **Description**                     |
|----------------|-----------------------------|----------|-------------------------------------|
| Sync Word      | `uint32`                    | 4 B      | Start of Frame (`0xCAFEBABE`)      |
| Timestamp      | `uint64`                    | 8 B      | Nanosecond precision epoch          |
| Telemetry      | `float[2]`, `uint8[3]...`   | 23 B     | Normalized sensor payload           |
| Checksum       | `uint32`                    | 4 B      | CRC-based integrity check           |

---
