import re,sys
r=open(sys.argv[1],'rb').read()   # the player's own ROM
w=lambda o:r[o]|r[o+1]<<8
L={}
def s(v,*k):
    for a in k: L[a]=v
s(1,0x35,0x36,0x3d,0x3e,0x41,0x42,0x46,0x50,0x52,0x55,0x56,0x57,0x58,0x59,0x5a,0x62,0x63,0x77,0x78,0x7c,0x7d,0x80,0x81,0x86,0x87,0x8d,0x98,0x9b,0x9c,0xa1,0xb0,0xb4,0xb5,0xb8,0xb9,0xba,0xe7,0xf0,0xf2,0xf3,0xf4,0xf7,0xf9)
s(1,*range(0xd0,0xde))
s(2,0x37,0x3f,0x40,0x43,0x44,0x48,0x4b,0x4c,0x4d,0x5d,0x5e,0x5f,0x60,0x64,0x65,0x70,0x71,0x72,0x7e,0x7f,0x84,0x85,0x8b,0x8c,0xbc,0xef,0xf1)
s(3,0x51,0x53,0x61,0x79,0x88,0x89,0x8a,0x99,0xb2,0xbd,0xe8,0xe9,0xea,0xeb,0xf5,0xf6)
s(4,0x3c,0x7a,0xb3,0xb7); s(5,0x6a,0x6b,0x6c,0xa0)
L[0xfb]=0; s(0,0x38,0x39,0x3a,0x3b,0x45,0x47,0x49,0x4a,0x4e,0x4f,0x54,0x5b,0x5c,0x75,0x7b,0x82,0x8e,0x8f,0x90,0x91,0x92,0x93,0x94,0x95,0x96,0x97,0x9d,0xa2,0xa6,0xa7,0xa8,0xa9,0xaa,0xab,0xac,0xad,0xae,0xaf,0xb1,0xbb,0xbf,0xde,0xdf,0xe0,0xe1,0xe2,0xe3,0xe4,0xf8,0xfa,0xfd,0xfe,0xff)
hi=w(0xCE600)
# DTE table at C0DFA0
DTE=r[0xDFA0:0xE0A0]
T="ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789!?/:\"'-.,_;#+()%~"
C1={2:'<TERRA>',3:'<LOCKE>',4:'<CYAN>',5:'<SHADOW>',6:'<EDGAR>',7:'<SABIN>',8:'<CELES>',9:'<STRAGO>',10:'<RELM>',11:'<SETZER>',12:'<MOG>',13:'<GAU>',14:'<GOGO>',15:'<UMARO>',1:' / ',0x13:' // ',0x15:'*',0x7f:' '}
def dlg(i,n=400):
    i&=0x3fff
    p=w(0xCE602+2*i);a=0xD0000+p+(0x10000 if i>=hi else 0);e=r.index(b'\0',a);o='';b=r[a:e];k=0
    while k<len(b):
        c=b[k]
        if c>=0x80:
            for q in DTE[2*(c-128):2*(c-128)+2]: o+=T[q-32] if 32<=q<32+len(T) else ' '
        elif c in(0x14,0x11,0x16): k+=1
        elif c in C1:o+=C1[c]
        elif 32<=c<32+len(T): o+=T[c-32]
        k+=1
    return re.sub(' +',' ',o)[:n]
def a24(o): return (w(o)|r[o+2]<<16)+0xA0000
def nch(o): # choices count of last dialogue
    return None
def dis(a,lastd=[None]):
    """returns (len, text, targets, stop)"""
    c=r[a]; 
    if c<0x35:
        n=r[a+1]&0x7f; return 2+n,'obj%02x %s'%(c,r[a+2:a+2+n].hex()),[],0
    if 0xc0<=c<=0xcf:
        n=(c&7)+1; cs=[w(a+1+2*i) for i in range(n)]; t=a24(a+1+2*n)
        return 4+2*n,'if%s %s -> %05x'%('&' if c>=0xc8 else '|',' '.join(('%03x=%d'%(x&0x7fff,x>>15)) for x in cs),t),[t],0
    if c in(0x73,0x74): n=r[a+3]*r[a+4]; return 5+n,'tiles%x %s'%(c,r[a+1:a+5].hex()),[],0
    if c==0xb6:
        n=0
        d=lastd[0]
        k=0
        if d is not None:
            p=w(0xCE602+2*d);q=0xD0000+p+(0x10000 if d>=hi else 0);k=r[q:r.index(b'\0',q)].count(0x15)
        k=k or 2
        t=[a24(a+1+3*i) for i in range(k)]
        return 1+3*k,'choice '+' '.join('%05x'%x for x in t),t,0
    if c==0xbe:
        n=r[a+1]; t=[];o=''
        for i in range(n):
            v=w(a+2+3*i)|r[a+4+3*i]<<16; t.append((v&0x3ffff)+0xa0000);o+=' %x:%05x'%(v>>20,t[-1])
        return 2+3*n,'case'+o,t,0
    if c in L:
        n=L[c]; b=r[a+1:a+1+n]
        if 0xd0<=c<=0xdd:
            f=b[0]|((c-0xd0)>>1)<<8
            return 2,('SET' if not c&1 else 'clr')+' %03x'%f,[],0
        if c in(0x4b,0x48):
            d=(b[0]|b[1]<<8)&0x3fff; lastd[0]=d; return 3,'say %x "%s"'%(d,dlg(d)),[],0
        if c==0xb2: t=a24(a+1); return 4,'call %05x'%t,[t],0
        if c==0xb3: t=a24(a+2); return 5,'call x%d %05x'%(b[0],t),[t],0
        if c==0xb7: t=a24(a+2); return 5,'ifbattle %02x -> %05x'%(b[0],t),[t],0
        if c==0xbd: t=a24(a+1); return 4,'maybe %05x'%t,[t],0
        if c==0xa0: t=(w(a+3)|r[a+5]<<16)&0x3ffff; return 6,'timer %d -> %05x'%(w(a+1),t+0xa0000),[t+0xa0000],0
        if c in(0x6a,0x6b,0x6c): return 6,'%s map %03x at %d,%d'%({0x6a:'loadA',0x6b:'load',0x6c:'parent'}[c],w(a+1)&0x1ff,b[2],b[3]),[],0
        if c in(0x4c,0x4d): return 3,'battle %02x bg %02x'%(b[0],b[1]),[],0
        if c==0x79: return 4,'party %d to map %03x'%(b[0],w(a+2)&0x1ff),[],0
        if c==0x80: return 2,'item %02x'%b[0],[],0
        if c in(0xe8,0xe9,0xea,0xeb): return 4,'var%d %s %d'%(b[0],{0xe8:'=',0xe9:'+=',0xea:'-=',0xeb:'cmp'}[c],w(a+2)),[],0
        if c in (0xfe,0xff): return 1,'ret',[],1
        return 1+n,'%02x %s'%(c,b.hex()),[],0
    return 1,'?? %02x'%c,[],1
def walk(a,out,limit=4000,depth=0):
    """linear listing with followed jumps; out: dict addr->(text)"""
    todo=[a]
    while todo and len(out)<limit:
        p=todo.pop(); ld=[None]
        while p not in out and p<0xCE600:
            n,t,tg,st=dis(p,ld); out[p]=t; todo+=[x for x in tg if x not in out and 0xa0000<=x<0xce600]
            # world/vehicle scripts follow loads to map 0..2
            if t.startswith('load') and int(t.split()[2],16)<3:
                break
            p+=n
            if st: break
    return out
def pname(m):
    i=r[0x2D8F00+33*m]; p=0xEF100+w(0x268400+2*i); o=''
    while r[p]: 
        c=r[p]; o+=T[c-32] if 32<=c<32+len(T) else ' '; p+=1
    return o
trig=[(m,)+tuple(r[0x40000+o:0x40002+o])+(a24(0x40002+o),) for m in range(415) for o in range(w(0x40000+m*2),w(0x40002+m*2),5)]
npc=[]
for m in range(415):
    for o in range(w(0x41a10+m*2),w(0x41a12+m*2),9):
        d=r[0x41a10+o:0x41a19+o]; v=d[0]|d[1]<<8|d[2]<<16
        npc.append((m,d[4]&127,d[5]&63,(v&0x3ffff)+0xa0000,((v>>22)|d[3]<<2)&0x3ff,d[4]>>7,d))
init=[(m,a24(0x11FA00+3*m)) for m in range(415)]
def doors(m):
    out=[]
    b=0x1FBB00
    for o in range(w(b+2*m),w(b+2*m+2),6):
        q=r[b+o:b+o+6]; d=q[2]|q[3]<<8; out.append((q[0],q[1],1,0,d&0x1ff,q[4],q[5],d>>9))
    b=0x2DF480
    for o in range(w(b+2*m),w(b+2*m+2),7):
        q=r[b+o:b+o+7]; d=q[3]|q[4]<<8; out.append((q[0],q[1],(q[2]&0x7f)+1,q[2]>>7,d&0x1ff,q[5],q[6],d>>9))
    return out
