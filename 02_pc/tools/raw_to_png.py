import argparse
import os
import cv2
import numpy as np

W, H = 800, 480
FRAME_BYTES = W * H * 2


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("raw")
    ap.add_argument("--frame", type=int, default=0)
    ap.add_argument("--out", default="")
    args = ap.parse_args()

    out = args.out or os.path.splitext(args.raw)[0] + f"_f{args.frame}.png"
    with open(args.raw, "rb") as f:
        f.seek(args.frame * FRAME_BYTES)
        data = f.read(FRAME_BYTES)
    if len(data) < FRAME_BYTES:
        raise SystemExit("frame index out of range")

    buf = np.frombuffer(data, dtype="<u2").reshape(H, W)
    r = ((buf >> 11) & 0x1F) * 255 // 31
    g = ((buf >> 5) & 0x3F) * 255 // 63
    b = (buf & 0x1F) * 255 // 31
    bgr = np.stack([b, g, r], axis=-1).astype(np.uint8)
    cv2.imwrite(out, bgr)
    print("saved:", out)


if __name__ == "__main__":
    main()
