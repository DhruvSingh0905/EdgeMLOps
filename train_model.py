import torch
import torch.nn as nn
import torch.optim as optim
import pandas as pd
import numpy as np
import json
import os

# --- Configuration ---
INPUT_FILE = "build/training_data.csv"
MODEL_PATH = "sentinel_v1.onnx"
CONFIG_PATH = "model_config.json"
EPOCHS = 500
BATCH_SIZE = 32
LEARNING_RATE = 0.001

class Autoencoder(nn.Module):
    def __init__(self):
        super(Autoencoder, self).__init__()
        self.encoder = nn.Sequential(
            nn.Linear(8, 5),
            nn.Tanh(),
            nn.Linear(5, 3), 
            nn.Tanh()
        )
        self.decoder = nn.Sequential(
            nn.Linear(3, 5),
            nn.Tanh(),
            nn.Linear(5, 8), 
            nn.Sigmoid() 
        )

    def forward(self, x):
        encoded = self.encoder(x)
        decoded = self.decoder(encoded)
        return decoded

def train():
    print(f"[*] Loading training data from {INPUT_FILE}...")
    
    if not os.path.exists(INPUT_FILE):
        print(f"[!] Error: {INPUT_FILE} not found.")
        return

    # 1. Load Data with Error Handling
    try:
        df = pd.read_csv(INPUT_FILE)
    except Exception as e:
        print(f"[!] CSV Read Error: {e}")
        return

    # CRITICAL: Drop any rows that failed to parse or are empty
    initial_rows = len(df)
    df = df.dropna()
    df = df.apply(pd.to_numeric, errors='coerce').dropna()
    
    if len(df) < initial_rows:
        print(f"[!] Dropped {initial_rows - len(df)} bad rows (NaNs detected).")

    if len(df) == 0:
        print("[!] Error: No valid data found. Did you run the simulation?")
        return

    raw_data = df.values.astype(np.float32)
    print(f"[*] Training on {len(raw_data)} samples.")

    # 2. Normalize
    min_vals = raw_data.min(axis=0)
    max_vals = raw_data.max(axis=0)
    
    # Safety: Prevent division by zero if a column is constant (e.g., Gear might stay 0)
    diff = max_vals - min_vals
    diff[diff == 0] = 1.0 
    
    normalized_data = (raw_data - min_vals) / diff
    tensor_data = torch.FloatTensor(normalized_data)
    
    dataset = torch.utils.data.TensorDataset(tensor_data, tensor_data)
    loader = torch.utils.data.DataLoader(dataset, batch_size=BATCH_SIZE, shuffle=True)

    # 3. Train
    model = Autoencoder()
    criterion = nn.MSELoss()
    optimizer = optim.Adam(model.parameters(), lr=LEARNING_RATE)

    print("[*] Training Autoencoder...")
    for epoch in range(EPOCHS):
        total_loss = 0
        for batch_x, _ in loader:
            optimizer.zero_grad()
            output = model(batch_x)
            loss = criterion(output, batch_x)
            loss.backward()
            optimizer.step()
            total_loss += loss.item()
        
        if (epoch+1) % 100 == 0:
            print(f"    Epoch [{epoch+1}/{EPOCHS}] Loss: {total_loss:.6f}")

    # 4. Save Config
    print(f"[*] Saving configuration to {CONFIG_PATH}...")
    config = {
        "min": min_vals.tolist(),
        "max": max_vals.tolist(), # We save the original max for reference
        "diff": diff.tolist(),    # Save the divisor for faster C++ inference
        "columns": list(df.columns)
    }
    with open(CONFIG_PATH, "w") as f:
        json.dump(config, f, indent=4)

    # 5. Export ONNX
    print(f"[*] Exporting model to {MODEL_PATH}...")
    dummy_input = torch.randn(1, 8)
    torch.onnx.export(
        model, 
        dummy_input, 
        MODEL_PATH,
        input_names=["input"],
        output_names=["output"],
        dynamic_axes={"input": {0: "batch_size"}, "output": {0: "batch_size"}}
    )
    
    print("[*] Success. Ready for C++ Inference.")

if __name__ == "__main__":
    train()