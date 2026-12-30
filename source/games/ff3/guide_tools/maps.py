from ev import *
from functools import lru_cache
def lz(p):
    n=w(p); s=r[p+2:p+n]; buf=bytearray(2048); bp=0x7de; o=bytearray(); i=0; f=0; k=0
    while i<len(s):
        if k==0: f=s[i];i+=1;k=8
        k-=1; b=f&1; f>>=1
        if i>=len(s): break
        if b: c=s[i];i+=1;o.append(c);buf[bp]=c;bp=(bp+1)&2047
        else:
            v=s[i]|s[i+1]<<8;i+=2; q=v&2047
            for _ in range((v>>11)+3): c=buf[q];q=(q+1)&2047;o.append(c);buf[bp]=c;bp=(bp+1)&2047
    return bytes(o)
@lru_cache(None)
def layout(i): 
    p=0x19CD90+3*i; return lz(0x19D1B0+(r[p]|r[p+1]<<8|r[p+2]<<16))
@lru_cache(None)
def props(i): return lz(0x19A800+w(0x19CD10+2*i))
def mp(m): return r[0x2D8F00+33*m:0x2D8F00+33*m+33]
def dims(m):
    b=mp(m)[0x17]; return 16<<(b>>6&3),16<<(b>>4&3)
class M:
    def __init__(s,m):
        q=mp(m); s.m=m; s.W,s.H=dims(m); i=(q[13]|q[14]<<8)&0x3ff
        L=layout(i) if i else bytes(s.W*s.H); L=L+bytes(max(0,s.W*s.H-len(L))); P=props(q[4]); s.L=L
        s.a=lambda x,y:P[L[(y%s.H)*s.W+x%s.W]]
        if m==0x14: s.a=lambda x,y:7 if y==50 and 37<=x<=39 else P[L[(y%s.H)*s.W+x%s.W]]      # the guarded gate of Narshe; gen.py joins the two sides
        if m==0xf2: s.a=lambda x,y:7 if y==39 and 56<=x<=58 else P[L[(y%s.H)*s.W+x%s.W]]      # the guards of Vector, the same
        s.b=lambda x,y:P[256+L[(y%s.H)*s.W+x%s.W]]
        for M_,X_,Y0,Y1 in ((0xa5,10,43,45),(0x12b,28,38,40),(0x12c,79,3,5),(0x161,43,10,11)):           # ways that open: the cellar in Mobliz, two doors in Darill's tomb, the cave in the Veldt
            if m==M_: A,B=s.a,s.b; s.a=lambda x,y:2 if x==X_ and Y0<=y<=Y1 else A(x,y); s.b=lambda x,y:15 if x==X_ and Y0<=y<=Y1 else B(x,y); break
        s.P=P
    def flood(s,x,y,z=None,stop=()):
        """tiles the player can walk to (rules of C048C1 and C04E48); stop: door tiles, entered but not walked over"""
        a=s.a(x,y); st0=(x,y)
        # on a bridge the door says which level (2 = under it; None = not known), elsewhere the tile does
        st=[(x,y,k) for k in (((1,2) if z is None else (z,)) if a&4 else (1,) if a&3==3 else (a&3 or 2,))]
        seen=set(st)
        def add(X,Y,z,a):
            if not(0<=X<s.W and 0<=Y<s.H): return
            if not a&4 and a&3!=3: z=a&3 or 2
            t=s.a(X,Y)
            if not t&4 and t&3!=3: z=t&3 or 2
            if (X,Y,z) not in seen: seen.add((X,Y,z)); st.append((X,Y,z))
        while st:
            x,y,z=st.pop()
            a=s.a(x,y); b=s.b(x,y); under=a&4 and z==2      # under a bridge no door or trigger works
            if (x,y) in stop and (x,y)!=st0 and not under: continue
            for dx,dy,m in ((0,-1,8),(1,0,1),(0,1,4),(-1,0,2)):
                if dx and a&0xc0 and not(a&4 and z==2):
                    up=(dx>0)==(not a&0x80); Y=y-1 if up else y+1; q=0x80 if a&0x80 else 0x40
                    if 0<=x+dx<s.W and 0<=Y<s.H:
                        t=s.a(x+dx,Y)
                        if t&q and t!=0xf7: add(x+dx,Y,z,a); continue
                if not b&15&m: continue
                X,Y=x+dx,y+dy
                if not(0<=X<s.W and 0<=Y<s.H): continue
                t=s.a(X,Y)
                if t&7==7: continue
                if a&4:
                    if t&(2 if z&1 else 1): continue
                elif t&3!=3:
                    if a&3==3:
                        if t&4: continue
                    elif (a&3^3)&t: continue
                add(X,Y,z,a)
        s.on={(x,y) for x,y,z in seen if not(s.a(x,y)&4 and z==2)}
        return {(x,y) for x,y,_ in seen}
if __name__=='__main__':
    import glob
    for m in range(415):
        try: M(m)
        except Exception as e: print(m,repr(e),mp(m)[13:15].hex())
    ram=open('/tmp/g1.ram','rb').read(); m=ram[0x82]|(ram[0x83]&1)<<8
    k=M(m); print('%x'%m,k.W,k.H,hex(ram[0x86]),hex(ram[0x87]),ram[0x7600:0x7800]==k.P[:512],sum(ram[0x10000+256*y+x]!=k.L[y*k.W+x] for y in range(k.H) for x in range(k.W)))
