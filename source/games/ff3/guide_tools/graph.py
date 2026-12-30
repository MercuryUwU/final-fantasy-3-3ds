from world import *
from collections import defaultdict
TMP=set(range(0x1a0,0x1af+1))|set(range(0x1b0,0x1c0))
RET=(0xa5eb3,0xa5e00+0xb3)
def wdis(a):
    """world scripts: conditions B0-BF like C0-CF, D2/D3 load map, FE end"""
    c=r[a]
    if 0xb0<=c<=0xbf:
        n=(c&7)+1; return 4+2*n,('if','&' if c>=0xb8 else '|',[w(a+1+2*i) for i in range(n)],a24(a+1+2*n))
    if c in(0xd2,0xd3): return 6,('load',w(a+1)&0x1ff,r[a+3],r[a+4])
    if c in(0xfe,0xff): return 1,('ret',)
    if c in (0xc8,0xc9): return 3,('set',)
    if c==0xe0: return 2,('w',)
    return None,('?%02x'%c,)
def fdis(a):
    c=r[a]
    if 0xc0<=c<=0xcf:
        n=(c&7)+1; return 4+2*n,('if','&' if c>=0xc8 else '|',[w(a+1+2*i) for i in range(n)],a24(a+1+2*n))
    n,t,tg,st=dis(a)
    if c in(0x6a,0x6b): return n,('load',w(a+1)&0x1ff,r[a+3],r[a+4])
    if c in(0x4b,0x48,0x4c,0x4d,0xb6): return n,('stop',)
    if c==0xb2: return n,('call',tg[0])
    if st: return n,('ret',)
    return n,('.',)
def paths(a,world,cond=(),depth=0,seen=()):
    """yield (dest,x,y,conds)"""
    k=0; got=None
    while k<60 and depth<9:
        k+=1
        if a in seen: return
        n,t=(wdis if world else fdis)(a)
        if t[0]=='load': got=(t[1],t[2],t[3],cond); a+=n; continue      # a scene can pass through other maps: the last one counts
        if got and (t[0] in('ret','stop','if') or t[0][0]=='?'): yield got; return
        if t[0] in('ret','stop') or t[0][0]=='?': return
        if got: a+=n; continue
        if t[0]=='call' :
            q=list(paths(t[1],world,cond,depth+3))
            if q: yield from q; return
        if t[0]=='if':
            cs=[(x&0x7fff,x>>15) for x in t[2]]
            if t[1]=='|':
                for c in cs:
                    if (c[0],1-c[1]) not in cond: yield from paths(t[3],world,cond+(c,),depth+1,seen+(a,))
                neg=tuple((f,1-v) for f,v in cs)
                if any((f,1-v) in cond for f,v in neg): return
                cond+=neg
            else:
                yield from paths(t[3],world,cond+tuple(cs),depth+1,seen+(a,))
        a+=n
    if got: yield got
def edges():
    E=[]
    for m in range(415):
        for (x,y,n,v,d,dx,dy,fl) in doors(m): E.append(dict(m=m,x=x,y=y,n=n,v=v,d=d,dx=dx,dy=dy,c=(),k='D',z=2 if fl&2 else 1))
        for t in trig:
            if t[0]!=m: continue
            got=set()
            for d,dx,dy,c in paths(t[3],m<3):
                if d in(5,0xb) : continue
                c=tuple(sorted({q for q in c if not 0x1a0<=q[0]<=0x1ff})) 
                if (d,dx,dy,c) in got: continue
                got.add((d,dx,dy,c)); E.append(dict(m=m,x=t[1],y=t[2],n=1,v=0,d=d,dx=dx,dy=dy,c=c,k='T'))
    return E
if __name__=='__main__':
    E=edges(); print(len(E),sum(e['k']=='T' for e in E))
    for e in E:
        if e['k']=='T' and (e['m']<3 or len(e['c'])>1): print('%x(%d,%d)->%x(%d,%d)'%(e['m'],e['x'],e['y'],e['d'],e['dx'],e['dy']),['%03x=%d'%c for c in e['c']])
