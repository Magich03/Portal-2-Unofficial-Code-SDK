"""Independently pack/decode probe RGB endpoints and measure integer color error."""
import argparse
import hashlib
import json
import struct
from pathlib import Path


def pack(record, points):
    def endpoint(n):
        return (record[4+n] >> 3) << 11 | (record[2+n] >> 2) << 5 | (record[n] >> 3)
    a, b = endpoint(0), endpoint(1)
    if (points == 4 and a <= b) or (points == 3 and a > b):
        a, b = b, a
    bits = sum(v << (2*i) for i, v in enumerate(record[6:22]))
    return struct.pack('<HHI', a, b, bits)


def decode(block):
    a, b, indices = struct.unpack('<HHI', block)
    def expand(v):
        r,g,bl=(v>>11)&31,(v>>5)&63,v&31
        return ((r<<3)|(r>>2),(g<<2)|(g>>4),(bl<<3)|(bl>>2))
    first,second=expand(a),expand(b)
    if a>b:
        palette=[first,second,tuple((2*x+y)//3 for x,y in zip(first,second)),tuple((x+2*y)//3 for x,y in zip(first,second))]
    else:
        palette=[first,second,tuple((x+y)//2 for x,y in zip(first,second)),(0,0,0)]
    return [palette[(indices>>(2*i))&3] for i in range(16)]


def main():
    parser=argparse.ArgumentParser();parser.add_argument('directory',type=Path);args=parser.parse_args()
    source=[]
    for seed in range(128):
        r=seed+1;block=[]
        for i in range(16):
            r=(r*1664525+1013904223)&0xffffffff
            v=seed*17*0x010101 if seed<16 else r&0xffffff
            block.append(((v>>16)&255,(v>>8)&255,v&255))
        source.append(block)
    data=[(args.directory/(n+'.bin')).read_bytes() for n in ('rgb_candidate','rgb_reference')]
    assert all(len(d)==512*26 for d in data)
    packed=[bytearray(),bytearray()];errors=[[],[]]
    for i in range(512):
        points=3+(i//2)%2
        for side in range(2):
            block=pack(data[side][i*26:(i+1)*26],points)
            packed[side].extend(block)
            errors[side].append(sum((a-b)**2 for rgb,decoded in zip(source[i//4],decode(block)) for a,b in zip(rgb,decoded)))
    for name,value in zip(('candidate','reference'),packed):
        (args.directory/(name+'-bc1-blocks.bin')).write_bytes(value)
    differences=[a-b for a,b in zip(*errors)]
    result={'cases':512,'packed_bytes_each':4096,'endpoint_mismatch_cases':sum(data[0][i:i+6]!=data[1][i:i+6] for i in range(0,len(data[0]),26)),
        'index_mismatch_cases':sum(data[0][i+6:i+22]!=data[1][i+6:i+22] for i in range(0,len(data[0]),26)),
        'candidate_better_cases':sum(d<0 for d in differences),'candidate_worse_cases':sum(d>0 for d in differences),'equal_error_cases':sum(d==0 for d in differences),
        'candidate_total_squared_rgb_error':sum(errors[0]),'reference_total_squared_rgb_error':sum(errors[1]),
        'largest_increase_squared_error':max(differences),'packed_sha256':[hashlib.sha256(p).hexdigest() for p in packed]}
    (args.directory/'rgb-comparison.json').write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(result,indent=2))
if __name__=='__main__':main()
