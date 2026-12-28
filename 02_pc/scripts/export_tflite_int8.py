"""把 Ultralytics 导出的 ONNX 转成 TFLite int8 (拆成 boxes/scores 两个输出, 避免 score 被坐标量程压没).
流程: ONNX 去掉末尾 Concat -> onnx2tf 转 SavedModel -> TFLiteConverter 全整型量化(代表数据集=训练图).
用法: python export_tflite_int8.py <onnx> <out_dir> <dataset_yaml_root>
依赖: tensorflow-cpu(>=2.20), onnx2tf, tf_keras, onnx, opencv-python, numpy
"""
import os, sys, glob, shutil
import numpy as np, cv2, onnx, onnx2tf, tensorflow as tf

IMG_SIZE = 320
CALIB_N = 120


def split_outputs(onnx_in, onnx_out):
    m = onnx.load(onnx_in)
    out_name = m.graph.output[0].name
    for i, n in enumerate(m.graph.node):
        if out_name in n.output:
            assert n.op_type == "Concat" and len(n.input) == 2, n.op_type
            box_name, cls_name = n.input[0], n.input[1]
            del m.graph.node[i]
            break
    ren = {box_name: "boxes", cls_name: "scores"}
    for n in m.graph.node:
        for k, v in enumerate(n.output):
            if v in ren:
                n.output[k] = ren[v]
        for k, v in enumerate(n.input):
            if v in ren:
                n.input[k] = ren[v]
    del m.graph.output[0]
    m.graph.output.append(onnx.helper.make_tensor_value_info("boxes", onnx.TensorProto.FLOAT, [1, 4, 2100]))
    m.graph.output.append(onnx.helper.make_tensor_value_info("scores", onnx.TensorProto.FLOAT, [1, 1, 2100]))
    onnx.checker.check_model(m)
    onnx.save(m, onnx_out)


def prep(path, size=IMG_SIZE):
    im = cv2.imread(path)
    h, w = im.shape[:2]
    r = min(size / h, size / w)
    nh, nw = int(round(h * r)), int(round(w * r))
    im = cv2.resize(im, (nw, nh))
    top, left = (size - nh) // 2, (size - nw) // 2
    c = np.full((size, size, 3), 114, np.uint8)
    c[top:top + nh, left:left + nw] = im
    return (c[:, :, ::-1].astype(np.float32) / 255.0)[None]


def main():
    onnx_in, out_dir, ds_root = sys.argv[1], sys.argv[2], sys.argv[3]
    os.makedirs(out_dir, exist_ok=True)
    onnx_2out = os.path.join(out_dir, "pingpong_tinyw07_320_2out.onnx")
    split_outputs(onnx_in, onnx_2out)
    saved_dir = os.path.join(out_dir, "saved_model_2out")
    if os.path.exists(saved_dir):
        shutil.rmtree(saved_dir)
    onnx2tf.convert(input_onnx_file_path=onnx_2out, output_folder_path=saved_dir, not_use_onnxsim=True)

    files = sorted(glob.glob(os.path.join(ds_root, "images", "train", "*.jpg")))[:CALIB_N]

    def rep():
        for f in files:
            yield [prep(f)]

    conv = tf.lite.TFLiteConverter.from_saved_model(saved_dir)
    conv.optimizations = [tf.lite.Optimize.DEFAULT]
    conv.representative_dataset = rep
    conv.target_spec.supported_ops = [tf.lite.OpsSet.TFLITE_BUILTINS_INT8]
    conv.inference_input_type = tf.int8
    conv.inference_output_type = tf.float32
    tfl = conv.convert()
    p_int8 = os.path.join(out_dir, "pingpong_tinyw07_320_int8.tflite")
    open(p_int8, "wb").write(tfl)
    print("int8 tflite:", p_int8, "%.1f KB" % (os.path.getsize(p_int8) / 1024))

    # Ethos-U55 直接调用需要输出也保持 int8。原来的文件保留 float32
    # 输出，便于和 PC 测试脚本保持兼容。
    conv.inference_output_type = tf.int8
    tfl_io_int8 = conv.convert()
    p_io_int8 = os.path.join(out_dir, "pingpong_tinyw07_320_ioint8.tflite")
    open(p_io_int8, "wb").write(tfl_io_int8)
    print("io-int8 tflite:", p_io_int8, "%.1f KB" % (os.path.getsize(p_io_int8) / 1024))


if __name__ == "__main__":
    main()
