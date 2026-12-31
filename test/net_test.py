"""net.py players outdir onlframes [key=val...] : starts N copies as real processes, host makes code, friends type it with the pad."""
import os,sys,subprocess as sp,time
n=int(sys.argv[1]);d=sys.argv[2];onl=sys.argv[3];kv=dict(a.split('=',1) for a in sys.argv[4:])
AL="ABCDEFGHJKLMNPQRSTUVWXYZ23456789";code=kv.get('code','ACBADBAC')
core=kv.get('core','./core.so');h=kv.get('h','./harness')
Z=kv.get('rom','wwfwfestp.zip')
nav=kv.get('nav',"1000-1005:0:2;1040-1045:0:2;1200-1205:0:3;1500-1505:0:0;")
base=dict(os.environ,WFNET_BROKERS=kv.get('brokers','broker.test:18830'),WFNET_STUN=kv.get('stun','stun.test:34780'),WFNET_DNS='127.0.0.1:5300',PACE=kv.get('pace','5000'),EVERY='99999',ONL=kv.get('onl',''),RNDF=kv.get('rndf','2000'),ONLN=onl)
for k in('LAG','JIT','LOSS'):
    if k in kv: base['WFNET_'+k]=kv[k]
ps=[]
for i in range(n):
    o=f"{d}/{i}";os.makedirs(o,exist_ok=True)
    for f in os.listdir(o):
        if f.endswith('.ppm') or f=='log':os.remove(f"{o}/{f}")
    e=dict(base,WFNET_LOG=f"{o}/log",RND=str(int(kv.get('rnd',0)) and int(kv['rnd'])+i))
    s=kv.get(f'nav{i}',nav);t=int(kv.get(f't{i}',kv.get('t',1600)))
    if i==0:
        e['WFNET_CODE']=code;s+=f"{t}-{t+5}:0:5;{t+60}-{t+65}:0:0;P{t+500};P{t+1900};"
        st=int(kv.get('startat',4300));s+=f"{st}-{st+5}:0:0;P{st-20};P{st+20};"
    else:
        s+=f"{t}-{t+5}:0:5;{t+30}-{t+35}:0:5;{t+60}-{t+65}:0:0;";t+=120+i*37
        for c in (kv.get('typed') or code):
            for _ in range(AL.index(c)+1): s+=f"{t}-{t+4}:0:4;";t+=10
            s+=f"{t}-{t+4}:0:7;";t+=10
        s+=f"P{t};{t+10}-{t+15}:0:0;P{t+60};P{t+1200};"
    for a,b in kv.items():
        if a==f'env{i}':
            for x in b.split(','): e.update([x.split('=')])
    if f'cut{i}' in kv: e['ONLN']=kv[f'cut{i}']
    ps.append(sp.Popen([h,kv.get(f'core{i}',core),Z,kv.get('frames','400000'),s,o],env=e,stdout=open(f"{o}/out",'w'),stderr=sp.STDOUT))
t0=time.time();lim=float(kv.get('limit',280))
for p in ps:
    try:p.wait(max(1,lim-(time.time()-t0)))
    except sp.TimeoutExpired:p.kill();print('KILLED (time limit)')
for i in range(n):
    print(f'--- copy {i}',open(f"{d}/{i}/out").read()[-260:].replace('\n',' | '));print(open(f"{d}/{i}/log").read()[-1100:] if os.path.exists(f"{d}/{i}/log") else 'no log')
