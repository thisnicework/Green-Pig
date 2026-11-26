"""카메라 캘리브레이션: 픽셀 좌표 → 전시장 바닥 좌표(m) 호모그래피.

좌표계: 전시장 바닥 기준, 원점 = 플랫폼 중심, x/y 단위 m.
(Unreal 쪽에서는 이 좌표를 100배 해서 cm로 사용)

주의: 천장 카메라는 사람 머리를 본다. 호모그래피는 캘리브레이션에 쓴 평면 높이에서만
정확하므로, 마커는 바닥이 아니라 머리 높이(약 1.5~1.6m) 평면에 두는 것이 좋다.
"""

import json

import numpy as np


class Homography:
    def __init__(self, H):
        self.H = np.asarray(H, dtype=float)

    @classmethod
    def from_points(cls, src, dst):
        """src(픽셀) 4점 이상 → dst(m) 대응으로 DLT 호모그래피를 계산."""
        src = np.asarray(src, dtype=float)
        dst = np.asarray(dst, dtype=float)
        if src.shape != dst.shape or src.ndim != 2 or src.shape[1] != 2 or src.shape[0] < 4:
            raise ValueError("need >= 4 matching 2D point pairs")

        rows = []
        for (x, y), (u, v) in zip(src, dst):
            rows.append([-x, -y, -1, 0, 0, 0, u * x, u * y, u])
            rows.append([0, 0, 0, -x, -y, -1, v * x, v * y, v])
        _, _, vt = np.linalg.svd(np.asarray(rows))
        h = vt[-1].reshape(3, 3)
        return cls(h / h[2, 2])

    def apply(self, pts):
        """(N,2) 점 배열을 변환. 한 점이어도 (1,2) 배열을 돌려준다."""
        pts = np.atleast_2d(np.asarray(pts, dtype=float))
        homog = np.hstack([pts, np.ones((pts.shape[0], 1))])
        out = homog @ self.H.T
        return out[:, :2] / out[:, 2:3]


def load_calibrations(path):
    """calibration.json 로드.

    형식:
    {
      "cam1": {"pixels": [[u,v],...], "floor_m": [[x,y],...]},
      ...
    }
    """
    with open(path, "r", encoding="utf-8") as f:
        data = json.load(f)
    calibs = {}
    for name, entry in data.items():
        calibs[name] = Homography.from_points(entry["pixels"], entry["floor_m"])
    return calibs
