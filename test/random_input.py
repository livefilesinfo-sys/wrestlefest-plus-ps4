import random,sys
random.seed(int(sys.argv[1]));s="1000-1004:0:2;1030-1034:0:2;1060-1064:0:2;1090-1094:0:2;1200-1204:0:3;"
nav=sys.argv[2]
f=1450
for c in nav: s+="%d-%d:0:%s;"%(f,f+4,c);f+=60
n=int(sys.argv[3])
while f<n:
    for p in range(4):
        b=random.choice([0,8,4,5,6,7,6,7,0,3 if random.random()<.15 else 0]);l=random.randint(3,25);s+="%d-%d:%d:%d;"%(f,f+l,p,b)
        if random.random()<.03:s+="%d-%d:%d:2;"%(f,f+4,p)
    f+=30
print(s)
