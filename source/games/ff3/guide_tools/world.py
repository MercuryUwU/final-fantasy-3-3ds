from maps import *
WL=[lz(0x2ED434),lz(0x2F6A56),lz(0x2F9D17)]
def wp(wd,t): return w(0x2E9B14+(0x200 if wd==1 else 0)+2*t)
def ok(wd,x,y,bit=0x10): return not wp(wd,WL[wd][(y&255)*256+(x&255)])&bit
def comp(wd,bit=0x10,stop=()):           # stop: tiles that lead into a map; nobody walks over them
    C={};n=0
    for i in range(65536):
        s=(i&255,i>>8)
        if s in C or s in stop or not ok(wd,*s,bit): continue
        n+=1;C[s]=n;st=[s]
        while st:
            x,y=st.pop()
            for q in ((x+1,y),(x-1,y),(x,y+1),(x,y-1)):
                q=(q[0]&255,q[1]&255)
                if q not in C and q not in stop and ok(wd,*q,bit): C[q]=n;st.append(q)
    return C
if __name__=='__main__':
    from collections import Counter,defaultdict
    for wd in (0,1):
        print('props',Counter(hex(wp(wd,WL[wd][i])) for i in range(65536)).most_common(24))
        C=comp(wd); g=defaultdict(list)
        for d in doors(wd): g[C.get((d[0],d[1]))].append('%s(%d,%d)%x'%(pname(d[4]),d[0],d[1],d[4]))
        for t in trig:
            if t[0]==wd: g[C.get((t[1],t[2]))].append('T(%d,%d)'%(t[1],t[2]))
        for k,v in g.items(): print(wd,k,sum(1 for c in C.values() if c==k),v)
