"""把 X-AnyLabeling 标注(rectangle) 转成 YOLO detect 数据集 (train/val 按场次划分)."""
import json, os, shutil, glob

SRC = r"D:\PingPongCar\03_data\annotated\20261227_pingpong"
DST = r"D:\PingPongCar\03_data\datasets\v1_pingpong"
CLASSES = ["pingpong"]
VAL_PREFIXES = ("rec_0010",)

def main():
    for sub in ("images/train", "images/val", "labels/train", "labels/val"):
        os.makedirs(os.path.join(DST, sub), exist_ok=True)
    n_train = n_val = boxes = 0
    for seq in sorted(os.listdir(SRC)):
        p = os.path.join(SRC, seq)
        if not os.path.isdir(p):
            continue
        for jf in sorted(glob.glob(os.path.join(p, "*.json"))):
            d = json.load(open(jf, encoding="utf-8"))
            w, h = d["imageWidth"], d["imageHeight"]
            jpg = jf[:-5] + ".jpg"
            if not os.path.exists(jpg):
                continue
            split = "val" if d["imagePath"].startswith(VAL_PREFIXES) else "train"
            name = os.path.basename(jpg)
            lines = []
            for sh in d.get("shapes", []):
                if sh["label"] not in CLASSES:
                    continue
                xs = [q[0] for q in sh["points"]]
                ys = [q[1] for q in sh["points"]]
                x0, x1 = max(0.0, min(xs)), min(w, max(xs))
                y0, y1 = max(0.0, min(ys)), min(h, max(ys))
                cx, cy = (x0 + x1) / 2.0 / w, (y0 + y1) / 2.0 / h
                bw, bh = (x1 - x0) / w, (y1 - y0) / h
                lines.append(f"{CLASSES.index(sh['label'])} {cx:.6f} {cy:.6f} {bw:.6f} {bh:.6f}")
                boxes += 1
            shutil.copy2(jpg, os.path.join(DST, "images", split, name))
            with open(os.path.join(DST, "labels", split, name[:-4] + ".txt"), "w") as f:
                f.write("\n".join(lines) + ("\n" if lines else ""))
            if split == "train":
                n_train += 1
            else:
                n_val += 1
    yaml_txt = f"""path: {DST.replace(chr(92), '/')}
train: images/train
val: images/val
nc: {len(CLASSES)}
names: {CLASSES}
"""
    open(os.path.join(DST, "data.yaml"), "w", encoding="utf-8").write(yaml_txt)
    print(f"train {n_train} val {n_val} boxes {boxes}")

if __name__ == "__main__":
    main()
