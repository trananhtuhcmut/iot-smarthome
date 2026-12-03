import argparse
import os
import shutil
import socket
import subprocess
import sys
import threading
import time

BASE_DIR = os.path.dirname(os.path.abspath(__file__))

COLORS = {
    "MOSQUITTO": "\033[93m",  # Vàng
    "CORE":      "\033[92m",  # Xanh lá
    "WEB":       "\033[96m",  # Xanh ngọc
    "AI":        "\033[95m",  # Tím
    "MOCK":      "\033[94m",  # Xanh dương
    "RUNNER":    "\033[97m",  # Trắng
}
RESET = "\033[0m"


def enable_ansi_windows():
    if os.name == "nt":
        os.system("")


def is_port_open(host: str, port: int, timeout: float = 0.4) -> bool:
    try:
        with socket.create_connection((host, port), timeout=timeout):
            return True
    except OSError:
        return False


def find_mosquitto() -> str | None:
    exe = shutil.which("mosquitto")
    if exe:
        return exe
    for path in (
        r"C:\Program Files\mosquitto\mosquitto.exe",
        r"C:\Program Files (x86)\mosquitto\mosquitto.exe",
    ):
        if os.path.isfile(path):
            return path
    return None


def stream_logs(tag: str, proc: subprocess.Popen):
    color = COLORS.get(tag, "")
    prefix = f"{color}[{tag:9s}]{RESET} "
    try:
        assert proc.stdout is not None
        for line in proc.stdout:
            print(f"{prefix}{line.rstrip()}", flush=True)
    except Exception:
        pass


def start_process(tag: str, cmd: list[str], env: dict) -> subprocess.Popen:
    print(f"{COLORS['RUNNER']}[RUNNER   ]{RESET} Khoi dong {tag}: {' '.join(cmd)}", flush=True)
    proc = subprocess.Popen(
        cmd,
        cwd=BASE_DIR,
        env=env,
        stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT,
        text=True,
        encoding="utf-8",
        errors="replace",
        bufsize=1,
    )
    t = threading.Thread(target=stream_logs, args=(tag, proc), daemon=True)
    t.start()
    return proc


def stop_all(procs: list[tuple[str, subprocess.Popen]]):
    print(f"\n{COLORS['RUNNER']}[RUNNER   ]{RESET} Dang dung toan bo dich vu Gateway...", flush=True)
    for _, proc in reversed(procs):
        if proc.poll() is None:
            proc.terminate()

    deadline = time.time() + 3.0
    for tag, proc in reversed(procs):
        if proc.poll() is None:
            remain = max(0.1, deadline - time.time())
            try:
                proc.wait(timeout=remain)
            except subprocess.TimeoutExpired:
                print(f"[RUNNER   ] Ep tat {tag}...", flush=True)
                proc.kill()
    print("[RUNNER   ] Da tat sach toan bo dich vu.", flush=True)


def main():
    enable_ansi_windows()

    parser = argparse.ArgumentParser(description="Chay tron bo Local IoT Gateway (Layer 2)")
    parser.add_argument("--with-mock", action="store_true", help="Chay kem mach ESP32-S3 gia lap")
    parser.add_argument("--no-ai", action="store_true", help="Bo qua Edge AI Worker (test nhe khong can GPU/webcam)")
    parser.add_argument("--no-web", action="store_true", help="Bo qua Local LAN Web UI (port 8000)")
    parser.add_argument("--no-mosquitto", action="store_true", help="Khong bat Mosquitto (neu da chay san)")
    args = parser.parse_args()

    env = os.environ.copy()
    env["PYTHONUNBUFFERED"] = "1"
    env["PYTHONIOENCODING"] = "utf-8"

    py = sys.executable
    procs: list[tuple[str, subprocess.Popen]] = []

    try:
        # 1. Mosquitto MQTT Broker
        if not args.no_mosquitto:
            if is_port_open("127.0.0.1", 1883):
                print("[RUNNER   ] CANH BAO: Cong 1883 da co tien trinh chay (co the la Mosquitto Service).")
                print("[RUNNER   ] Neu ESP32 khong noi duoc, hay vao services.msc tat 'Mosquitto Broker' roi chay lai.")
            else:
                mosq_exe = find_mosquitto()
                conf_path = os.path.join(BASE_DIR, "mosquitto", "mosquitto.conf")
                if not mosq_exe:
                    print("[RUNNER   ] LOI: Khong tim thay mosquitto.exe! Hay cai Eclipse Mosquitto truoc.")
                    sys.exit(1)
                if not os.path.isfile(conf_path):
                    print(f"[RUNNER   ] LOI: Thieu file cau hinh {conf_path}")
                    sys.exit(1)

                procs.append(("MOSQUITTO", start_process("MOSQUITTO", [mosq_exe, "-c", conf_path, "-v"], env)))

                # Chờ tối đa 5 giây cho Broker mở xong cổng 1883
                for _ in range(25):
                    if is_port_open("127.0.0.1", 1883, timeout=0.2):
                        break
                    time.sleep(0.2)

        # 2. Danh sách các dịch vụ Python cần chạy
        services: list[tuple[str, str]] = [("CORE", os.path.join("core", "gateway_core.py"))]
        if not args.no_web:
            services.append(("WEB", os.path.join("web_ui", "server.py")))
        if not args.no_ai:
            services.append(("AI", os.path.join("edge_ai", "ai_worker.py")))
        if args.with_mock:
            services.append(("MOCK", os.path.join("mock_tools", "mock_s3_hub.py")))

        for tag, rel_path in services:
            full_path = os.path.join(BASE_DIR, rel_path)
            if not os.path.isfile(full_path):
                print(f"[RUNNER   ] Bo qua {tag} vi khong tim thay file: {rel_path}")
                continue
            procs.append((tag, start_process(tag, [py, full_path], env)))
            time.sleep(0.8)

        print("\n============================================================")
        print("  GATEWAY DA SAN SANG! Nhan Ctrl + C de tat tat ca dich vu.")
        print("  - LAN Web UI : http://127.0.0.1:8000")
        print("  - MQTT Broker: 0.0.0.0:1883")
        print("============================================================\n", flush=True)

        while True:
            time.sleep(1)
            # Kiểm tra nếu Gateway Core tự thoát bất thường
            for tag, proc in procs:
                code = proc.poll()
                if code is not None and tag == "CORE":
                    print(f"[RUNNER   ] {tag} vua dung dot ngot (exit code={code}).")
                    return

    except KeyboardInterrupt:
        pass
    finally:
        stop_all(procs)


if __name__ == "__main__":
    main()