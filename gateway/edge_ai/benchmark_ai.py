import glob
import os
import time
import cv2
import torch
from ultralytics import YOLO

try:
    import pynvml
    PYNVML_OK = True
except ImportError:
    PYNVML_OK = False

BASE_DIR = os.path.dirname(os.path.abspath(__file__))
PERSON_WEIGHT = os.path.join(BASE_DIR, "weights", "yolo11n.pt")
FIRE_WEIGHT   = os.path.join(BASE_DIR, "weights", "fire_best.pt")
VALID_IMG_DIR = os.path.join(BASE_DIR, "datasets", "fire_smoke", "valid", "images")

NUM_TEST_IMAGES = 100  # Number of images used for average measurement
WARMUP_FRAMES   = 10   # Number of warm-up frames before timing


def load_test_frames(limit: int):
    """Preload up to `limit` images into RAM to eliminate disk I/O latency during benchmarking."""
    paths = sorted(glob.glob(os.path.join(VALID_IMG_DIR, "*.*")))[:limit]
    frames = []
    for p in paths:
        img = cv2.imread(p)
        if img is not None:
            frames.append(cv2.resize(img, (640, 480)))
    return frames


def get_gpu_util(handle):
    if not handle:
        return 0.0
    try:
        return float(pynvml.nvmlDeviceGetUtilizationRates(handle).gpu)
    except Exception:
        return 0.0


def run_benchmark(device: str, frames: list):
    use_cuda = device.startswith("cuda")
    use_half = use_cuda

    person_model = YOLO(PERSON_WEIGHT)
    fire_model = YOLO(FIRE_WEIGHT) if os.path.exists(FIRE_WEIGHT) else None
    fire_ids = []
    if fire_model is not None:
        fire_ids = [
            cid for cid, cname in fire_model.names.items()
            if any(k in str(cname).lower() for k in ("fire", "smoke", "flame"))
        ]

    # Initialize GPU % monitoring if running CUDA
    nvml_handle = None
    if use_cuda and PYNVML_OK:
        try:
            pynvml.nvmlInit()
            nvml_handle = pynvml.nvmlDeviceGetHandleByIndex(0)
        except Exception:
            pass

    print(f"\n>>> Running Benchmark on [{device.upper()}] (FP16={use_half}, {len(frames)} images)...")

    # 1. Warm-up (not timed)
    for i in range(min(WARMUP_FRAMES, len(frames))):
        person_model.predict(frames[i], classes=[0], conf=0.60, imgsz=640, device=device, half=use_half, verbose=False)
        if fire_model and fire_ids:
            fire_model.predict(frames[i], classes=fire_ids, conf=0.45, imgsz=640, device=device, half=use_half, verbose=False)
    if use_cuda:
        torch.cuda.synchronize()

    # 2. Measure actual inference time
    latencies_ms = []
    gpu_samples = []

    for frame in frames:
        if use_cuda:
            torch.cuda.synchronize()
        t0 = time.perf_counter()

        person_model.predict(frame, classes=[0], conf=0.60, imgsz=640, device=device, half=use_half, verbose=False)
        if fire_model and fire_ids:
            fire_model.predict(frame, classes=fire_ids, conf=0.45, imgsz=640, device=device, half=use_half, verbose=False)

        if use_cuda:
            torch.cuda.synchronize()  # Must wait for GPU to finish before stopping timer
        t1 = time.perf_counter()

        latencies_ms.append((t1 - t0) * 1000.0)
        if nvml_handle:
            gpu_samples.append(get_gpu_util(nvml_handle))

    if nvml_handle:
        pynvml.nvmlShutdown()

    avg_ms = sum(latencies_ms) / len(latencies_ms)
    min_ms = min(latencies_ms)
    max_ms = max(latencies_ms)
    fps = 1000.0 / avg_ms
    avg_gpu = (sum(gpu_samples) / len(gpu_samples)) if gpu_samples else 0.0

    return {
        "device": device.upper(),
        "precision": "FP16" if use_half else "FP32",
        "avg_ms": avg_ms,
        "min_ms": min_ms,
        "max_ms": max_ms,
        "fps": fps,
        "gpu_util": avg_gpu,
    }


def main():
    frames = load_test_frames(NUM_TEST_IMAGES)
    if not frames:
        print(f"No test images found at: {VALID_IMG_DIR}")
        return

    print(f"Preloaded {len(frames)} 640x480 images into RAM.")
    res_cpu = run_benchmark("cpu", frames)

    res_gpu = None
    if torch.cuda.is_available():
        gpu_name = torch.cuda.get_device_name(0)
        res_gpu = run_benchmark("cuda", frames)
    else:
        gpu_name = "CUDA unavailable"

    print("\n" + "=" * 78)
    print(f"DUAL-MODEL BENCHMARK RESULTS (Person + Fire/Smoke) | GPU: {gpu_name}")
    print("=" * 78)
    print(f"| {'Device':<10} | {'Precision':<12} | {'Avg (ms)':<10} | {'Min/Max (ms)':<15} | {'AI FPS':<10} | {'GPU %':<7} |")
    print(f"|{'-'*12}|{'-'*14}|{'-'*12}|{'-'*17}|{'-'*12}|{'-'*9}|")
    for r in [res_cpu, res_gpu]:
        if not r:
            continue
        mm = f"{r['min_ms']:.1f} / {r['max_ms']:.1f}"
        print(f"| {r['device']:<10} | {r['precision']:<12} | {r['avg_ms']:<10.2f} | {mm:<15} | {r['fps']:<10.1f} | {r['gpu_util']:<7.1f} |")

    if res_gpu:
        speedup = res_cpu["avg_ms"] / res_gpu["avg_ms"]
        print(f"\n=> GPU Speedup Factor: {speedup:.2f}x faster than CPU!")
    print("=" * 78)


if __name__ == "__main__":
    main()