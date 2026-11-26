"""천장 카메라 검출 융합: 픽셀 → 바닥 좌표 → 카메라 간 병합 → 사람 트랙.

처리 흐름
1. ingest(): 카메라 검출을 받아 바닥 좌표로 변환하고, 시간 버킷(기본 50ms)에 쌓는다.
2. flush(now): 버킷 처리가 끝난 것만 골라서
   a) 같은 버킷 안에서 거리 merge_m 이내 검출은 같은 사람으로 병합 (카메라 겹침 영역)
   b) 기존 트랙과 gate_m 이내에서 greedy 매칭 (트랙당 한 번만 갱신)
   c) 매칭 안 된 검출은 새 트랙 (확정까지 confirm_hits 회 필요)
3. 트랙 위치는 α-β 필터로 평활화하고 속도를 추정한다.
4. snapshot(now): 확정된 트랙을 VR 쪽으로 보낼 형태로 반환한다.
"""

import math
from dataclasses import dataclass


@dataclass
class Detection:
    cam: str
    t: float      # 초 (Pi에서 찍은 타임스탬프, 서버 시계와 동기화되어 있다고 가정)
    u: float      # 픽셀
    v: float
    conf: float


@dataclass
class Track:
    id: int
    x: float
    y: float
    t: float
    vx: float = 0.0
    vy: float = 0.0
    hits: int = 1


class Fuser:
    def __init__(
        self,
        calibs,
        bucket_s=0.05,
        latency_s=0.10,
        gate_m=0.6,
        merge_m=0.5,
        min_conf=0.5,
        alpha=0.6,
        beta=0.2,
        max_age_s=1.0,
        confirm_hits=2,
    ):
        self.calibs = calibs
        self.bucket_s = bucket_s
        self.latency_s = latency_s
        self.gate_m = gate_m
        self.merge_m = merge_m
        self.min_conf = min_conf
        self.alpha = alpha
        self.beta = beta
        self.max_age_s = max_age_s
        self.confirm_hits = confirm_hits

        self.pending = {}   # bucket index -> list of (cam, t, x, y, conf)
        self.tracks = []
        self._next_id = 1

    # ---------- 입력 ----------

    def ingest(self, det: Detection):
        if det.conf < self.min_conf or det.cam not in self.calibs:
            return False
        x, y = self.calibs[det.cam].apply([[det.u, det.v]])[0]
        bucket = int(math.floor(det.t / self.bucket_s))
        self.pending.setdefault(bucket, []).append((det.cam, det.t, float(x), float(y), det.conf))
        return True

    def flush(self, now):
        """버킷 종료 + latency_s 가 지난 버킷만 처리한다 (늦게 도착하는 카메라 데이터 대기)."""
        ready = [b for b in self.pending if (b + 1) * self.bucket_s <= now - self.latency_s]
        for b in sorted(ready):
            self._process_bucket(self.pending.pop(b))
        self._expire(now)

    # ---------- 내부 ----------

    def _process_bucket(self, points):
        # a) 같은 시간대의 카메라 간 중복 병합 (신뢰도 높은 것부터)
        merged = []
        for cam, t, x, y, conf in sorted(points, key=lambda p: -p[4]):
            for m in merged:
                if math.hypot(m["x"] - x, m["y"] - y) < self.merge_m:
                    n = m["n"]
                    m["x"] = (m["x"] * n + x) / (n + 1)
                    m["y"] = (m["y"] * n + y) / (n + 1)
                    m["t"] = (m["t"] * n + t) / (n + 1)
                    m["n"] = n + 1
                    break
            else:
                merged.append({"x": x, "y": y, "t": t, "n": 1})

        # b) 기존 트랙과 greedy 매칭 (가까운 쌍부터, 트랙/검출 각각 한 번만)
        pairs = []
        for mi, m in enumerate(merged):
            for tr in self.tracks:
                px, py = self._predict(tr, m["t"])
                d = math.hypot(px - m["x"], py - m["y"])
                if d < self.gate_m:
                    pairs.append((d, mi, tr.id))
        pairs.sort()

        used_m, used_t = set(), set()
        by_id = {tr.id: tr for tr in self.tracks}
        for _, mi, tid in pairs:
            if mi in used_m or tid in used_t:
                continue
            self._update(by_id[tid], merged[mi]["x"], merged[mi]["y"], merged[mi]["t"])
            used_m.add(mi)
            used_t.add(tid)

        # c) 매칭 안 된 검출은 새 트랙 후보
        for mi, m in enumerate(merged):
            if mi in used_m:
                continue
            self.tracks.append(Track(id=self._next_id, x=m["x"], y=m["y"], t=m["t"]))
            self._next_id += 1

    def _predict(self, tr: Track, t):
        dt = max(0.0, t - tr.t)
        return tr.x + tr.vx * dt, tr.y + tr.vy * dt

    def _update(self, tr: Track, x, y, t):
        dt = t - tr.t
        px, py = self._predict(tr, t)
        rx, ry = x - px, y - py
        tr.x = px + self.alpha * rx
        tr.y = py + self.alpha * ry
        if dt > 1e-3:
            tr.vx += self.beta * rx / dt
            tr.vy += self.beta * ry / dt
        tr.t = max(tr.t, t)
        tr.hits += 1

    def _expire(self, now):
        self.tracks = [tr for tr in self.tracks if now - tr.t <= self.max_age_s]

    # ---------- 출력 ----------

    def snapshot(self, now):
        """VR 쪽으로 보낼 확정 트랙 목록 (현재 시각으로 예측한 위치)."""
        people = []
        for tr in self.tracks:
            if tr.hits < self.confirm_hits:
                continue
            x, y = self._predict(tr, now)
            people.append({
                "id": tr.id,
                "x": round(x, 3),
                "y": round(y, 3),
                "vx": round(tr.vx, 3),
                "vy": round(tr.vy, 3),
                "hits": tr.hits,
            })
        return {"t": now, "people": people}
