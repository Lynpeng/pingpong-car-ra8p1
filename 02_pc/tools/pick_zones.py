import argparse
import json
import os
import cv2
import numpy as np

NAMES = ["ENTRY", "BOX"]
COLORS = [(0, 255, 255), (0, 255, 0)]


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("image")
    ap.add_argument("--out", default="")
    args = ap.parse_args()

    img = cv2.imread(args.image)
    if img is None:
        raise SystemExit("cannot read image: " + args.image)
    h, w = img.shape[:2]

    polys = []
    cur = []
    idx = 0

    def redraw():
        canvas = img.copy()
        for i, poly in enumerate(polys):
            pts = np.array(poly, dtype=np.int32).reshape(-1, 1, 2)
            cv2.polylines(canvas, [pts], True, COLORS[i % len(COLORS)], 2)
            cv2.putText(canvas, NAMES[i % len(NAMES)], tuple(poly[0]), cv2.FONT_HERSHEY_SIMPLEX, 0.7, COLORS[i % len(COLORS)], 2)
        if cur:
            pts = np.array(cur, dtype=np.int32).reshape(-1, 1, 2)
            cv2.polylines(canvas, [pts], False, COLORS[idx % len(COLORS)], 1)
            for p in cur:
                cv2.circle(canvas, tuple(p), 3, (0, 0, 255), -1)
        cv2.putText(canvas, "L-click: add  R-click/Enter: finish  U: undo  R: reset  S: save  Q: quit", (10, h - 10),
                    cv2.FONT_HERSHEY_SIMPLEX, 0.5, (255, 255, 255), 1)
        return canvas

    def on_mouse(event, x, y, flags, param):
        nonlocal cur
        if event == cv2.EVENT_LBUTTONDOWN and idx < len(NAMES):
            cur.append((x, y))
            print(f"{NAMES[idx]} point {len(cur)}: ({x}, {y})")

    cv2.namedWindow("pick_zones", cv2.WINDOW_NORMAL)
    cv2.resizeWindow("pick_zones", w, h)
    cv2.setMouseCallback("pick_zones", on_mouse)

    while True:
        cv2.imshow("pick_zones", redraw())
        key = cv2.waitKey(20) & 0xFF
        if key == 27 or key == ord("q"):
            break
        if key == 13 or key == 32:
            if len(cur) >= 3 and idx < len(NAMES):
                polys.append(cur)
                print(f"{NAMES[idx]} done: {cur}")
                cur = []
                idx += 1
        if key == ord("u") and cur:
            cur.pop()
        if key == ord("r"):
            polys = []
            cur = []
            idx = 0
        if key == ord("s"):
            if len(polys) == 2:
                data = {NAMES[i]: [list(p) for p in polys[i]] for i in range(2)}
                out = args.out or os.path.splitext(args.image)[0] + "_zones.json"
                with open(out, "w", encoding="utf-8") as f:
                    json.dump(data, f, indent=2)
                ov = os.path.splitext(args.image)[0] + "_zones.png"
                cv2.imwrite(ov, redraw() if not cur else img.copy())
                print("saved:", out, ov)
            else:
                print("need 2 polygons (ENTRY, then BOX)")

    cv2.destroyAllWindows()


if __name__ == "__main__":
    main()
