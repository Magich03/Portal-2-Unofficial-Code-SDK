
#include "tier1/bitbuf.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#define check(x) do {if(!(x)){fprintf(stderr,"bitbuf assertion %d\n",__LINE__);exit(2);}}while(0)
int main(int argc,char**argv){
 if(argc!=2)return 1;FILE*out=fopen(argv[1],"wb");if(!out)return 1;
 unsigned seed=12345;
 for(int offset=0;offset<32;++offset)for(int round=0;round<32;++round){
  alignas(16) unsigned char data[256]={},fast[256]={},expected[256]={};
  unsigned values[32]; int widths[32],pos=offset;
  bf_write w(data,sizeof(data));w.SeekToBit(offset);
  CBitWrite fw(fast,sizeof(fast));for(int i=0;i<offset;++i)fw.WriteOneBit(0);
  for(int i=0;i<32;++i){int bits=(i+round)%32+1;seed=seed*1664525u+1013904223u;unsigned mask=bits==32?~0u:((1u<<bits)-1);unsigned value=seed&mask;values[i]=value;widths[i]=bits;
   w.WriteUBitLong(value,bits);fw.WriteUBitLong(value,bits);
   for(int b=0;b<bits;++b,++pos)expected[pos/8]|=((value>>b)&1u)<<(pos%8);
  }
  fw.TempFlush();check(!w.IsOverflowed()&&!fw.IsOverflowed());check(memcmp(data,expected,256)==0);check(memcmp(fast,expected,256)==0);
  bf_read r(data,sizeof(data));old_bf_read old(data,sizeof(data));check(r.Seek(offset)&&old.Seek(offset));
  for(int i=0;i<32;++i){check(r.PeekUBitLong(widths[i])==values[i]);check(r.ReadUBitLong(widths[i])==values[i]);check(old.ReadUBitLong(widths[i])==values[i]);}
  check(r.GetNumBitsRead()==pos&&old.GetNumBitsRead()==pos);
  for(unsigned char b:data){float v=b;check(fwrite(&v,4,1,out)==1);}
 }

 for(int offset=0;offset<32;++offset)for(int n=0;n<32;++n){
  alignas(16) unsigned char data[256]={},fast[256]={},payload[80],got[80]={};
  for(int i=0;i<80;++i)payload[i]=static_cast<unsigned char>(i*73+n);
  int bits=n*17+1,skip=n%4;
  bf_write w(data,256);w.SeekToBit(offset);CBitWrite fw(fast,256);for(int i=0;i<offset;++i)fw.WriteOneBit(0);
  check(w.WriteBits(payload+skip,bits));check(fw.WriteBits(payload+skip,bits));
  float coord=(n-16)*123.03125f;
  w.WriteBitCoord(coord);fw.WriteBitCoord(coord);
  for(int mode=0;mode<3;++mode){w.WriteBitCoordMP(coord,EBitCoordType(mode));fw.WriteBitCoordMP(coord,EBitCoordType(mode));}
  w.WriteString("native bit buffer");fw.WriteString("native bit buffer");fw.TempFlush();
  check(!w.IsOverflowed()&&!fw.IsOverflowed());
#ifdef PORTAL2_SOURCE_CANDIDATE
  // The archived CBitWrite has invalid coordinate flags and partial-byte spill.
  // Check the corrected source writer against independently validated standard output.
  check(memcmp(data,fast,256)==0);
#endif

  bf_read r(data,256);old_bf_read old(data,256);r.Seek(offset);old.Seek(offset);r.ReadBits(got,bits);
  for(int b=0;b<bits;++b)check(((got[b/8]>>(b%8))&1)==((payload[skip+b/8]>>(b%8))&1));
  old.ReadBits(got,bits);check(r.ReadBitCoord()==coord);check(old.ReadBitCoord()==coord);
  for(int mode=0;mode<3;++mode){float quantum=mode==2?1.f:(mode==1?8.f:32.f);float expected=int(coord*quantum)/quantum;check(r.ReadBitCoordMP(EBitCoordType(mode))==expected);check(old.ReadBitCoordMP(EBitCoordType(mode))==expected);}
  char str[32];check(r.ReadString(str,32)&&strcmp(str,"native bit buffer")==0);check(old.ReadString(str,32)&&strcmp(str,"native bit buffer")==0);
  check(r.GetNumBitsRead()==w.GetNumBitsWritten());check(old.GetNumBitsRead()==w.GetNumBitsWritten());
  for(unsigned char b:data){float v=b;check(fwrite(&v,4,1,out)==1);}
 }

 for(int offset=0;offset<32;++offset)for(int n=0;n<128;++n){
  alignas(16) unsigned char data[128]={},fast[128]={};
  bf_write w(data,128);w.SeekToBit(offset);CBitWrite fw(fast,128);for(int i=0;i<offset;++i)fw.WriteOneBit(0);
  const unsigned boundaries[]={0,1,15,16,17,255,256,257,4095,4096,4097,0xffffffffu,0x80000000u};
  seed=seed*1664525u+1013904223u;unsigned value=n<13?boundaries[n]:seed;
  w.WriteUBitVar(value);fw.WriteUBitVar(value);
  int varBits=value<16?6:(value<256?10:(value<4096?14:34));check(w.GetNumBitsWritten()==offset+varBits);
  int bits=n%16+1;float coord=float(n & ((1u<<bits)-1))+(n%32)/32.f;
  for(int mode=0;mode<3;++mode){w.WriteBitCellCoord(coord,bits,EBitCoordType(mode));fw.WriteBitCellCoord(coord,bits,EBitCoordType(mode));}
  fw.TempFlush();check(!w.IsOverflowed()&&!fw.IsOverflowed());check(memcmp(data,fast,128)==0);
  bf_read r(data,128);old_bf_read old(data,128);r.Seek(offset);old.Seek(offset);check(r.ReadUBitVar()==value);check(old.ReadUBitVar()==value);
  for(int mode=0;mode<3;++mode){float scale=mode==2?1.f:(mode==1?8.f:32.f);float expected=int(coord*scale)/scale;check(r.ReadBitCellCoord(bits,EBitCoordType(mode))==expected);check(old.ReadBitCellCoord(bits,EBitCoordType(mode))==expected);}
  check(r.GetNumBitsRead()==w.GetNumBitsWritten()&&old.GetNumBitsRead()==w.GetNumBitsWritten());
  for(unsigned char b:data){float v=b;check(fwrite(&v,4,1,out)==1);}
 }

 // Wide strings retain UTF-16 code units, truncate output but consume the input.
 for(int offset=0;offset<32;++offset)for(int line=0;line<2;++line)for(int cap=1;cap<=10;++cap){
  alignas(16) unsigned char data[128]={};bf_write w(data,128);w.SeekToBit(offset);
  const unsigned short units[]={0x41,0x20ac,0xd83d,0xde00,0xffff,10,0x42,0};
  for(unsigned short unit:units)w.WriteWord(unit);w.WriteByte(0x5a);
  bf_read r(data,128);old_bf_read old(data,128);r.Seek(offset);old.Seek(offset);
  wchar_t text[12],other[12];for(int i=0;i<12;++i)text[i]=other[i]=0x1234;
  int count=-1,oldCount=-1;bool ok=r.ReadWString(text,cap,line!=0,&count),oldOk=old.ReadWString(other,cap,line!=0,&oldCount);
  int available=line?5:7,kept=available<cap-1?available:cap-1;
  check(ok==(available<cap)&&oldOk==ok&&count==kept&&oldCount==kept);
  check(memcmp(text,other,sizeof(text))==0&&text[kept]==0);
  for(int i=0;i<kept;++i)check(text[i]==units[i]);for(int i=kept+1;i<12;++i)check(text[i]==0x1234);
  check(r.GetNumBitsRead()==offset+(line?6:8)*16&&old.GetNumBitsRead()==r.GetNumBitsRead());
  if(line){check(r.ReadWord()==0x42&&old.ReadWord()==0x42);check(r.ReadWord()==0&&old.ReadWord()==0);}
  check(r.ReadByte()==0x5a&&old.ReadByte()==0x5a);
 }

 for(unsigned unit=0;unit<65536;++unit){
  alignas(16) unsigned char data[32]={};int offset=unit%32;bf_write w(data,32);w.SeekToBit(offset);
  wchar_t text[]={static_cast<wchar_t>(unit),0};check(w.WriteString(text));
  // Native bf_write's signed-short path clears the high bit of wchar_t.
  unsigned raw=0x3f000000u+(unit<<7);float f;memcpy(&f,&raw,4);w.WriteBitFloat(f);
  bf_read r(data,32);r.Seek(offset);check(r.ReadWord()==(unit&32767));if(unit)check(r.ReadWord()==0);
  check(r.ReadUBitLong(32)==raw);check(w.GetNumBitsWritten()==offset+(unit?32:16)+32);
#ifdef PORTAL2_SOURCE_CANDIDATE
  alignas(16) unsigned char fast[32]={};CBitWrite fw(fast,32);for(int i=0;i<offset;++i)fw.WriteOneBit(0);
  check(fw.WriteString(text));fw.TempFlush();bf_read fr(fast,32);fr.Seek(offset);check(fr.ReadWord()==unit);if(unit)check(fr.ReadWord()==0);
#endif
  for(unsigned char b:data){float v=b;check(fwrite(&v,4,1,out)==1);}
 }
 for(int offset=0;offset<32;++offset){
  alignas(16) unsigned char data[32]={};bf_write w(data,32);w.SeekToBit(offset);check(w.WriteString(static_cast<const wchar_t*>(nullptr)));check(w.GetNumBitsWritten()==offset+16);
  bf_read r(data,32);r.Seek(offset);check(r.ReadWord()==0);
 }

 for(int width=1;width<=32;++width)for(int offset=0;offset<32;++offset){
  alignas(16) unsigned char data[64]={};bf_write w(data,64);w.SeekToBit(offset);
  int maximum=width==32?0x7fffffff:int((1u<<(width-1))-1),minimum=-maximum-1;
  int values[]={0,maximum,minimum,-1,maximum/2};
  for(int value:values)w.WriteSBitLong(value,width);
  bf_read r(data,64);old_bf_read old(data,64);r.Seek(offset);old.Seek(offset);
  for(int value:values){
   check(r.ReadSBitLong(width)==value);int oldValue=old.ReadSBitLong(width);
#ifdef PORTAL2_SOURCE_CANDIDATE
   check(oldValue==value);
#else
   // Archived old reader mishandles width1 through a zero-bit unsigned read.
   if(width>1)check(oldValue==value);
#endif
  }
 }
 // Record partial overflow state as well as bytes: native writes the sign separately.
 for(int width=1;width<=32;++width)for(int limit=0;limit<=33;++limit){
  alignas(16) unsigned char data[16]={};bf_write w(data,16,limit);w.SetAssertOnOverflow(false);
  w.WriteSBitLong(-1,width);
  for(unsigned char b:data){float v=b;check(fwrite(&v,4,1,out)==1);}
  float status[]={float(w.GetNumBitsWritten()),float(w.IsOverflowed())};check(fwrite(status,4,2,out)==2);
 }
 fclose(out);return 0;
}
