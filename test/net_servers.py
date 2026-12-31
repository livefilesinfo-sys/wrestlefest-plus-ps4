# test stand-ins on this machine: MQTT broker 18830, STUN 34780, DNS 5300 (answers 127.0.0.1)
import socket,threading,struct,socketserver
subs={};L=threading.Lock()
def rx(s,n):
    b=b''
    while len(b)<n:
        x=s.recv(n-len(b))
        if not x: raise EOFError
        b+=x
    return b
def client(s):
    mine=[]
    try:
        while 1:
            t=rx(s,1)[0];n=sh=0
            while 1:
                c=rx(s,1)[0];n|=(c&127)<<sh;sh+=7
                if not c&128:break
            b=rx(s,n)
            if t>>4==1: s.sendall(b'\x20\x02\0\0')
            elif t>>4==8:
                l=struct.unpack('>H',b[2:4])[0];top=b[4:4+l]
                with L: subs.setdefault(top,[]).append(s);mine.append(top)
                s.sendall(b'\x90\x03'+b[:2]+b'\0')
            elif t>>4==3:
                l=struct.unpack('>H',b[:2])[0]
                with L:
                    for x in subs.get(b[2:2+l],[]):
                        try:x.sendall(bytes([0x30,len(b)&127|(128 if len(b)>127 else 0)])+(bytes([len(b)>>7]) if len(b)>127 else b'')+b)
                        except OSError:pass
            elif t>>4==12: s.sendall(b'\xd0\0')
            elif t>>4==14: break
    except (EOFError,OSError):pass
    with L:
        for t in mine:
            if s in subs[t]:subs[t].remove(s)
    s.close()
def mq():
    l=socket.socket();l.setsockopt(socket.SOL_SOCKET,socket.SO_REUSEADDR,1);l.bind(('127.0.0.1',18830));l.listen()
    while 1:threading.Thread(target=client,args=(l.accept()[0],),daemon=1).start()
def stun():
    s=socket.socket(socket.AF_INET,socket.SOCK_DGRAM);s.bind(('127.0.0.1',34780))
    while 1:
        d,a=s.recvfrom(999);ip=socket.inet_aton(a[0]);k=d[4:8]
        s.sendto(b'\1\1\0\x0c'+d[4:20]+b'\0\x20\0\x08\0\1'+struct.pack('>H',a[1]^0x2112)+bytes(x^y for x,y in zip(ip,k)),a)
def dns():
    s=socket.socket(socket.AF_INET,socket.SOCK_DGRAM);s.bind(('127.0.0.1',5300))
    while 1:
        d,a=s.recvfrom(999);s.sendto(d[:2]+b'\x81\x80\0\1\0\1\0\0\0\0'+d[12:]+b'\xc0\x0c\0\1\0\1\0\0\0\x3c\0\4\x7f\0\0\1',a)
for f in(mq,stun,dns):threading.Thread(target=f,daemon=1).start()
threading.Event().wait()
