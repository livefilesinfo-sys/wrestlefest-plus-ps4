import struct,sys,collections
def load(fn):
    d=open(fn,'rb').read(); ph,=struct.unpack_from('<Q',d,32); n,=struct.unpack_from('<H',d,56); segs=[]
    for i in range(n):
        t,f,off,va,pa,fs,ms,al=struct.unpack_from('<IIQQQQQQ',d,ph+i*56)
        if t==0x61000000: dl=off
        if t==2: dyn=(off,fs)
        if t in(1,0x61000010): segs.append((va,va+ms))
        if t==7: print('TLS',hex(va),hex(fs),hex(ms))
    E=[struct.unpack_from('<qQ',d,dyn[0]+j*16) for j in range(dyn[1]//16)]
    g=lambda tag:[v for t,v in E if t==tag][0]
    so=dl+g(0x61000035); st=dl+g(0x61000039)
    cs=lambda o:d[so+o:d.index(b'\0',so+o)].decode()
    print('NEEDED',[cs(v) for t,v in E if t==1]); print('modules',[cs(v&0xffffffff) for t,v in E if t==0x6100000f]); print('libs',{(v>>48):cs(v&0xffffffff) for t,v in E if t==0x61000015})
    R=[]
    for a,b in((0x6100002f,0x61000031),(0x61000029,0x6100002d)):
        for i in range(g(b)//24):
            off,info,add=struct.unpack_from('<QQq',d,dl+g(a)+i*24); nm,inf,oth,shn,val,sz=struct.unpack_from('<IBBHQQ',d,st+(info>>32)*24)
            R.append((off,info&0xffffffff,cs(nm),add))
    ins=lambda x:any(a<=x<b for a,b in segs)
    print('segs',[(hex(a),hex(b)) for a,b in segs]); print('relocs',len(R),collections.Counter(r[1] for r in R),'bad targets',sum(r[1]==8 and not ins(r[3]) for r in R),'bad offsets',sum(not ins(r[0]) for r in R),'null syms',sum(r[1]!=8 and not r[2] for r in R))
    print('imports',len({r[2] for r in R if r[2]}))
load(sys.argv[1])
