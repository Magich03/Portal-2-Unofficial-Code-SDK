"""Compare packed DXT1 images against the legacy public-API corpus."""
import argparse
import hashlib
import json
import struct
from pathlib import Path
from analyze_compressonator_probe import decode


def read(path):
    data=path.read_bytes();p=0;records={}
    while p<len(data):
        fmt,side,pattern,source_size,packed_size,ok=struct.unpack_from('<6I',data,p);p+=24
        assert source_size==side*side*4 and p+source_size+packed_size<=len(data)
        source=data[p:p+source_size];p+=source_size
        packed=data[p:p+packed_size];p+=packed_size
        if fmt==13 and ok:
            assert packed_size==side*side//2
            key=(side,pattern);assert key not in records
            records[key]=(source,packed)
    assert p==len(data)
    return records


def errors(side,source,packed):
    rgb_error=0;weighted=0.0
    weights=(0.3086000084877014,0.6093999743461609,0.0820000022649765)
    for y in range(0,side,4):
        for x in range(0,side,4):
            start=((y//4)*(side//4)+x//4)*8;block=packed[start:start+8]
            a,b,indices=struct.unpack('<HHI',block)
            # Ordinary DXT1 conversion must not manufacture transparency.
            if a<=b:assert all(((indices>>(2*i))&3)!=3 for i in range(16))
            colors=decode(block)
            for by in range(4):
                for bx in range(4):
                    pixel=((y+by)*side+x+bx)*4
                    for c in range(3):
                        error=(source[pixel+c]-colors[by*4+bx][c])**2
                        rgb_error+=error;weighted+=weights[c]*error
    return rgb_error,weighted


def main():
    parser=argparse.ArgumentParser();parser.add_argument('candidate',type=Path);parser.add_argument('reference',type=Path);parser.add_argument('output',type=Path);parser.add_argument('--expected-cases',type=int,default=24);a=parser.parse_args()
    candidate,reference=read(a.candidate),read(a.reference);assert candidate.keys()==reference.keys() and len(candidate)==a.expected_cases
    records=[]
    for key in sorted(candidate):
        src,cp=candidate[key];rs,rp=reference[key];assert src==rs
        ce,cw=errors(key[0],src,cp);re,rw=errors(key[0],src,rp)
        records.append({'side':key[0],'pattern':key[1],'exact_bytes':cp==rp,'candidate_rgb_error':ce,'reference_rgb_error':re,'candidate_weighted_error':cw,'reference_weighted_error':rw})
    result={'cases':len(records),'exact_images':sum(r['exact_bytes'] for r in records),'weighted_better':sum(r['candidate_weighted_error']<r['reference_weighted_error']-1e-6 for r in records),'weighted_worse':sum(r['candidate_weighted_error']>r['reference_weighted_error']+1e-6 for r in records),'candidate_weighted_total':sum(r['candidate_weighted_error'] for r in records),'reference_weighted_total':sum(r['reference_weighted_error'] for r in records),'records':records,'input_hashes':{str(p):hashlib.sha256(p.read_bytes()).hexdigest() for p in (a.candidate,a.reference)}}
    a.output.write_text(json.dumps(result,indent=2)+'\n');print(json.dumps({k:v for k,v in result.items() if k not in ('records','input_hashes')},indent=2))
if __name__=='__main__':main()
