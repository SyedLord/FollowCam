"""Resize YuNet's static ONNX shape annotations. Preserve all graph nodes and weights."""
from pathlib import Path
import hashlib

def uint(n):
    return bytes([n]) if n < 128 else bytes([128 | (n & 127)]) + uint(n >> 7)

def fields(blob):
    pos = 0
    def number():
        nonlocal pos
        value = shift = 0
        while True:
            byte = blob[pos]
            pos += 1
            value |= (byte & 127) << shift
            if byte < 128:
                return value
            shift += 7
    while pos < len(blob):
        key = number()
        wire = key & 7
        if wire == 0:
            yield key, number()
        else:
            length = number() if wire == 2 else {1:8,5:4}[wire]
            yield key, blob[pos:pos+length]
            pos += length

def pack(key, value):
    wire = key & 7
    return uint(key) + (uint(value) if wire == 0 else (uint(len(value)) if wire == 2 else b'') + value)

def change(blob, path, fn):
    if not path:
        return fn(blob)
    return b''.join(pack(k, change(v,path[1:],fn) if k>>3 == path[0] else v) for k,v in fields(blob))

def graph(blob):
    out = []
    for k,v in fields(blob):
        if k>>3 == 13: # drop stale intermediate shape hints
            continue
        if k>>3 in (11,12):
            name = dict(fields(v))[10].decode()
            if name == 'input':
                dims = [1,3,192,320]
            else:
                kind, stride = name.split('_')
                dims = [1,192*320//int(stride)**2,dict(cls=1,obj=1,bbox=4,kps=10)[kind]]
            v = change(v,[2,1,2],lambda _: b''.join(pack(10,pack(8,n)) for n in dims))
        out.append(pack(k,v))
    return b''.join(out)

model = Path('deps/yunet.onnx').read_bytes()
assert hashlib.sha256(model).hexdigest() == '8f2383e4dd3cfbb4553ea8718107fc0423210dc964f9f4280604804ed2552fa4'
Path('dist/followcam/data/yunet.onnx').write_bytes(change(model,[7],graph))
