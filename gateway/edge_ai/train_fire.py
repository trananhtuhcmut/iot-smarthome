import os
from ultralytics import YOLO

BASE_DIR = os.path.dirname(os.path.abspath(__file__))
DATA_YAML = os.path.join(BASE_DIR, "datasets", "fire_smoke", "data.yaml")
BASE_WEIGHT = os.path.join(BASE_DIR, "weights", "yolo11n.pt")


def main():
    # Check data.yaml before training
    if not os.path.exists(DATA_YAML):
        print(f"Missing {DATA_YAML}. Please extract the Roboflow dataset into the proper directory!")
        return

    model = YOLO(BASE_WEIGHT)

    # Optimized configuration for RTX 4050 Laptop (6GB VRAM)
    model.train(
        data=DATA_YAML,
        epochs=50,          # Total training epochs (50 is ideal for Transfer Learning)
        imgsz=640,          # Input image size matching inference
        batch=16,           # Fits 6GB VRAM (lower to 8 if Out of Memory occurs)
        device=0,           # Force training on GPU RTX 4050 (index 0)
        workers=4,          # Number of CPU threads loading images for GPU
        amp=True,           # Automatic Mixed Precision (FP16) acceleration on Tensor Core
        patience=15,        # Early Stopping if mAP does not improve for 15 epochs
        project=os.path.join(BASE_DIR, "runs"),
        name="fire_yolo11n",
    )


# REQUIRED if __name__ == "__main__" guard on Windows when workers > 0!
if __name__ == "__main__":
    main()