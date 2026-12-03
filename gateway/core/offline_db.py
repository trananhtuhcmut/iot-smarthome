import sqlite3
import threading
import time
from typing import List, Tuple


class OfflineBufferDB:
    """
    Manages the Store-and-Forward buffer queue using SQLite.
    Ensures no data is lost during Internet outages and syncs to CoreIOT in FIFO order.
    """

    def __init__(self, db_path: str = "gateway_buffer.db"):
        self.db_path = db_path
        # Lock synchronizes across threads (Thread-safe), preventing concurrent read/write conflicts
        self._lock = threading.Lock()
        self._conn = sqlite3.connect(self.db_path, check_same_thread=False)
        self._init_db()

    def _init_db(self):
        with self._lock:
            cur = self._conn.cursor()
            # Enable WAL mode for smoother concurrent read/write and fewer "database is locked" errors
            cur.execute("PRAGMA journal_mode=WAL;")
            # Queue table for CoreIOT telemetry uploads (v1/gateway/telemetry)
            cur.execute("""
                CREATE TABLE IF NOT EXISTS cloud_queue (
                    id INTEGER PRIMARY KEY AUTOINCREMENT,
                    payload_json TEXT NOT NULL,
                    created_at INTEGER NOT NULL
                )
            """)
            # Event/alert history table for LAN Web UI (Phase 3) & Reporting
            cur.execute("""
                CREATE TABLE IF NOT EXISTS event_logs (
                    id INTEGER PRIMARY KEY AUTOINCREMENT,
                    ts_ms INTEGER NOT NULL,
                    source TEXT NOT NULL,
                    event_type TEXT NOT NULL,
                    detail TEXT NOT NULL
                )
            """)
            self._conn.commit()

    def enqueue_telemetry(self, payload_json: str) -> int:
        """Append 1 CoreIOT-formatted JSON packet to the queue and return total pending count."""
        now_ms = int(time.time() * 1000)
        with self._lock:
            cur = self._conn.cursor()
            cur.execute(
                "INSERT INTO cloud_queue (payload_json, created_at) VALUES (?, ?)",
                (payload_json, now_ms),
            )
            self._conn.commit()
            cur.execute("SELECT COUNT(*) FROM cloud_queue")
            return cur.fetchone()[0]

    def peek_batch(self, limit: int = 10) -> List[Tuple[int, str]]:
        """Fetch up to `limit` OLDEST packets in FIFO order (without deleting yet)."""
        with self._lock:
            cur = self._conn.cursor()
            cur.execute(
                "SELECT id, payload_json FROM cloud_queue ORDER BY id ASC LIMIT ?",
                (limit,),
            )
            return cur.fetchall()

    def delete_by_id(self, row_id: int) -> None:
        """Only delete a packet from SQLite after CoreIOT confirms PUBACK."""
        with self._lock:
            cur = self._conn.cursor()
            cur.execute("DELETE FROM cloud_queue WHERE id = ?", (row_id,))
            self._conn.commit()

    def count_queue(self) -> int:
        """Count the number of pending packets in the queue."""
        with self._lock:
            cur = self._conn.cursor()
            cur.execute("SELECT COUNT(*) FROM cloud_queue")
            return cur.fetchone()[0]

    def log_event(self, source: str, event_type: str, detail: str) -> None:
        """Record activity logs (switch toggles, AI alerts, network offline/online)."""
        now_ms = int(time.time() * 1000)
        with self._lock:
            cur = self._conn.cursor()
            cur.execute(
                "INSERT INTO event_logs (ts_ms, source, event_type, detail) VALUES (?, ?, ?, ?)",
                (now_ms, source, event_type, detail),
            )
            self._conn.commit()

    def close(self):
        with self._lock:
            self._conn.close()