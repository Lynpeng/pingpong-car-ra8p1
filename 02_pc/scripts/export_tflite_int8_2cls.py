import os, sys, glob, shutil
from pathlib import Path
import numpy as np
import cv2
import onnx
from onnx import helper, TensorProto
import onnx2tf
import tensorflow as tf

IMG_SIZE = 320
CALIB_N = 140

def split_outputs(onnx_in, onnx_out):
    m = onnx.load(onnx_in)
    if len(m.graph.output) != 1:
        raise RuntimeError(f'expected one output, got {len(m.graph.output)}')
    out_name = m.graph.output[0].name
    concat = None
    for n in m.graph.node:
        if out_name in n.output:
            concat = n
            break
    if concat is None or concat.op_type != 'Concat' or len(concat.input) != 2:
        raise RuntimeError(f'final output is not 2-input Concat: {concat.op_type if concat else None}')
    box_name, score_name = concat.input
    # Remove final concat and expose its two inputs.
    m.graph.node.remove(concat)
    for n in m.graph.node:
        for i, v in enumerate(n.output):
            if v == box_name:
                n.output[i] = 'boxes'
            elif v == score_name:
                n.output[i] = 'scores'
    for n in m.graph.node:
        for i, v in enumerate(n.input):
            if v == out_name:
                n.input[i] = box_name
    del m.graph.output[:]
    m.graph.output.extend([
        helper.make_tensor_value_info('boxes', TensorProto.FLOAT, [1, 4, 2100]),
        helper.make_tensor_value_info('scores', TensorProto.FLOAT, [1, 2, 2100]),
    ])
    onnx.checker.check_model(m)
    onnx.save(m, onnx_out)
    return box_name, score_name

def prep(path, size=IMG_SIZE):
    im = cv2.imread(path)
    if im is None:
        raise RuntimeError(path)
    h, w = im.shape[:2]
    r = min(size / h, size / w)
    nh, nw = int(round(h * r)), int(round(w * r))
    im = cv2.resize(im, (nw, nh))
    top, left = (size - nh) // 2, (size - nw) // 2
    c = np.full((size, size, 3), 114, np.uint8)
    c[top:top + nh, left:left + nw] = im
    return (c[:, :, ::-1].astype(np.float32) / 255.0)[None]

def main():
    if len(sys.argv) != 3:
        raise SystemExit('usage: convert_2cls.py <onnx> <out_dir>')
    onnx_in, out_dir = sys.argv[1], sys.argv[2]
    out = Path(out_dir)
    out.mkdir(parents=True, exist_ok=True)
    onnx_2out = out / 'pingpong_tinyw07_320_2cls_2out.onnx'
    split_outputs(onnx_in, onnx_2out)
    print('split onnx:', onnx_2out, onnx_2out.stat().st_size)
    saved_dir = out / 'saved_model_2out'
    if saved_dir.exists():
        shutil.rmtree(saved_dir)
    pkg_root = out / 'package'
    files = sorted((pkg_root / 'calib_images').glob('*.jpg'))[:CALIB_N]
    if len(files) != CALIB_N:
        raise RuntimeError(f'calibration images {len(files)} != {CALIB_N}')
    # onnx2tf 1.28 tries to download a 128x128 validation sample even when
    # conversion does not request output comparison. Supply local 320x320 data
    # to keep the conversion offline and aligned with the model input.
    import onnx2tf.onnx2tf as onnx2tf_impl
    sample = prep(str(files[0]))[0]
    onnx2tf_impl.download_test_image_data = lambda: np.repeat(sample[None, ...], 20, axis=0)
    onnx2tf.convert(input_onnx_file_path=str(onnx_2out), output_folder_path=str(saved_dir), not_use_onnxsim=True)
    def rep():
        for f in files:
            yield [prep(str(f))]
    conv = tf.lite.TFLiteConverter.from_saved_model(str(saved_dir))
    conv.optimizations = [tf.lite.Optimize.DEFAULT]
    conv.representative_dataset = rep
    conv.target_spec.supported_ops = [tf.lite.OpsSet.TFLITE_BUILTINS_INT8]
    conv.inference_input_type = tf.int8
    conv.inference_output_type = tf.float32
    tfl = conv.convert()
    p_floatout = out / 'pingpong_tinyw07_320_2cls_int8_floatout.tflite'
    p_floatout.write_bytes(tfl)
    print('int8 floatout:', p_floatout, p_floatout.stat().st_size)
    conv.inference_output_type = tf.int8
    tfl_io = conv.convert()
    p_io = out / 'pingpong_tinyw07_320_2cls_ioint8.tflite'
    p_io.write_bytes(tfl_io)
    print('int8 ioint8:', p_io, p_io.stat().st_size)

if __name__ == '__main__':
    main()
