from graph import *; from steps import parse
import functools,collections
E=edges()
wh=set(); E2=[]
for e in E:                     # the wheel of the airship: one way out, whatever the story says
    if e['k']=='T' and e['m'] in(6,7,0xb) and e['d']==0x1ff:
        if (e['m'],e['x'],e['y']) in wh: continue
        wh.add((e['m'],e['x'],e['y'])); e['c']={6:((0x176,1),),7:((0x246,0),),0xb:()}[e['m']]
        if e['m']==6: E2+=[dict(e,c=((0x07a,0),)),dict(e,c=((0x09d,1),))]
    E2.append(e)
E=E2; byM=collections.defaultdict(list)
for e in E: byM[e['m']].append(e)
def X(m,x,y,d,dx,dy,c=()):
    e=dict(m=m,x=x,y=y,n=1,v=0,d=d,dx=dx,dy=dy,c=c,k='X'); E.append(e); byM[m].append(e)
# steps that carry the player away on the same map (hooks, conveyors, lifts), found by running every one of them (tests/trgall.py): map, from, to, 1 = arrives on the upper level
MOVES=[
    (0x75,16,16,16,12,0),(0x75,16,13,17,16,0),(0xf3,11,25,19,25,0),(0x106,10,54,10,58,1),(0x106,6,31,6,27,1),(0x106,5,12,4,22,0),(0x106,4,22,9,22,0),(0x106,9,22,4,22,0),
    (0x106,19,25,10,45,0),(0x106,21,25,21,27,0),(0x106,21,27,21,24,0),(0x106,11,18,11,21,0),(0x106,11,21,11,17,0),(0x106,11,45,20,45,0),(0x107,24,17,40,30,0),(0x107,24,18,40,30,0),
    (0x107,42,41,42,38,0),(0x12b,56,20,56,14,0),(0x12f,7,16,7,19,0),(0x12f,12,19,12,16,0),(0x139,6,23,6,19,1),(0x139,18,23,18,15,1),(0x139,23,20,23,14,1),(0x13b,19,24,19,21,1),
    (0x14e,16,42,16,45,0),(0x14e,11,50,11,44,0),(0x14e,55,24,55,29,0),(0x14e,56,28,56,23,0),(0x177,47,53,48,55,0),(0x177,39,54,38,56,0),(0x177,36,53,37,55,0),(0x181,15,10,2,6,1),
    (0x5a,47,29,47,25,0),(0x5a,47,25,47,29,0),(0x18a,40,6,32,18,0),(0x18a,32,16,40,8,1),(0x18a,67,39,42,19,0),(0x18a,42,17,67,41,0),(0x18a,40,24,63,33,1),(0x18a,63,31,40,26,1),(0x18a,48,22,77,33,0),(0x18a,77,31,48,24,0),
    (0x18a,89,25,70,25,1),(0x18a,70,23,89,27,1),]
for m_,x_,y_,X_,Y_,z_ in MOVES:
    X(m_,x_,y_,m_,X_,Y_)
    if z_: E[-1]['z']=1
# scenes that walk on after the new map is there: where the player really ends up
LANDS=[
    (0x8e,56,5,17,8),(0xcf,85,50,71,52),(0x106,22,53,22,18),(0x106,22,54,22,18),(0x107,36,44,10,7),(0x107,37,44,10,7),(0x107,38,44,10,7),(0x107,49,48,22,13),
    (0x11b,57,7,35,24),(0x14b,81,60,112,13),(0x19a,8,14,48,24),]
for m_,x_,y_,X_,Y_ in LANDS:
    for e in byM[m_]:
        if e['k']=='T' and (e['x'],e['y'])==(x_,y_): e['dx'],e['dy']=X_,Y_
X(0,0,0,6,16,6,((0x1b9,1),)); X(1,0,0,0xb,16,9,((0x1b9,1),))      # the airship: X while it flies
for a_ in ((19,12,25,19),(25,19,40,12),(40,12,40,6),(36,28,67,39),(57,48,57,52),(82,30,89,25),(63,28,60,12)): X(0x18a,a_[0],a_[1],0x18a,a_[2],a_[3])     # the ground of the floating island opens
X(0x12c,71,10,0x12c,79,6,((0x2b5,1),)); X(0x12c,79,6,0x12c,71,10,((0x2b6,1),))
X(0x8c,72,10,0x91,26,11); X(0x23,9,12,0x119,14,55,((0x29e,1),)); X(1,237,50,0x118,26,52); X(1,117,157,0x13e,8,7)
for y in (33,39):
    for a,b in((28,25),(25,28),(21,19),(19,21)): X(0xdd,a,y,0xdd,b,y)
for c in ((0x48,1),(3,0)): X(0x14,38,51,0x14,38,49,(c,)); X(0x14,38,49,0x14,38,51,(c,))
X(0xf2,57,40,0xf2,57,38,((0x62b,0),)); X(0xf2,57,38,0xf2,57,40,((0x62b,0),)); X(0xf2,43,38,0xf2,57,37)
ST=parse(); goals=[]
for i,s in enumerate(ST):
    if 'W' in s['o']: continue
    npcs=any(t[:3]==(s['m'],s['x'],s['y']) for t in npc)
    g=dict(m=s['m'],x=s['x'],y=s['y'],n=1,v=0,d=None,c=(),k='N' if npcs else 'G',s=i)
    byM[s['m']].append(g)
print('max per map',sorted(((len(v),'%x'%k) for k,v in byM.items()),reverse=True)[:6])
MM=functools.lru_cache(None)(M); WD=[frozenset((e['x']+(0 if e['v'] else i),e['y']+(i if e['v'] else 0)) for e in byM[m] if e['k']=='D' or (e['k']=='T' and not e['c']) for i in range(e['n'])) for m in (0,1)]; CP=[comp(m,0x10,WD[m]) for m in (0,1)]+[{}]
def reach(fl,on,e,passable):
    for i in range(e['n']):
        x,y=(e['x'],e['y']+i) if e['v'] else (e['x']+i,e['y'])
        if (x,y) in on: return 1
        if (not passable(x,y) and e['n']<4) or e['k']=='N':
            if any(q in fl for q in ((x+1,y),(x-1,y),(x,y+1),(x,y-1))): return 1
        if e['k']=='N' and any(q in fl for q in ((x+2,y),(x-2,y),(x,y+2),(x,y-2))): return 1
    return 0
def wreach(wd,c,e):
    C=CP[wd]
    for i in range(e['n']):
        x,y=(e['x'],e['y']+i) if e['v'] else (e['x']+i,e['y'])
        for a in range(-1,2):
            for b in range(-1,2):
                if (not a or not b) and C.get((x+a&255,y+b&255))==c: return 1
    return 0
sets={}; setl=[]
def sid(m,mask):
    k=(m,mask)
    if k not in sets: sets[k]=len(setl); setl.append(k)
    return sets[k]
@functools.lru_cache(None)
def stops(m): return frozenset((e['x']+(0 if e['v'] else i),e['y']+(i if e['v'] else 0)) for e in byM[m] if e['k']=='D' for i in range(e['n']))
@functools.lru_cache(None)
def arr(m,x,y,z=None):
    L=byM[m]
    if m<3:
        c=CP[m].get((x,y))
        if c is None:
            for r_ in range(1,4):
                for a in range(-r_,r_+1):
                    for b in range(-r_,r_+1):
                        if c is None: c=CP[m].get((x+a&255,y+b&255))
        return sid(m,sum(1<<i for i,e in enumerate(L) if c is not None and wreach(m,c,e)))
    k=MM(m); fl=k.flood(x,y,z,stops(m))
    return sid(m,sum(1<<i for i,e in enumerate(L) if reach(fl,k.on,e,lambda x,y:k.a(x,y)&7!=7)))
def back(m,wd,dx,dy):
    L=byM[wd]
    if min((abs(e['x']-dx)+abs(e['y']-dy) for e in L),default=99)<=6: return dx,dy
    for e in L:
        if e['d']==m: return e['x'],e['y']
    return dx,dy
for e in E:
    if e['d']==0x1ff:
        e['to']=[]
        for w_ in (0,1):
            L=byM[w_]; near=min((abs(q['x']-e['dx'])+abs(q['y']-e['dy']) for q in L),default=99)<=6
            K={arr(w_,q['x'],q['y']) for q in L if q['d']==e['m'] and q['k']!='X'}; K={k for k in K if setl[k][1]}
            if near or len(K)<2: e['to'].append(arr(w_,*back(e['m'],w_,e['dx'],e['dy'])))
            else:                       # several doors of the world lead here (chocobo stables): only what is near all of them
                m_=-1
                for k in K: m_&=setl[k][1]
                print('several',hex(e['m']),w_,[hex(setl[k][1]) for k in K]); e['to'].append(sid(w_,m_))
    else: e['to']=[arr(e['d'],e['dx'],e['dy'],e.get('z'))]*2
if __name__=='__main__':
    print(len(setl),'sets',len(E),'edges')
    un=[e for e in E if not any(s[0]==e['m'] and s[1]>>byM[e['m']].index(e)&1 for s in setl)]
    print('never reached',len(un),[('%x'%e['m'],e['x'],e['y'],'%x'%e['d']) for e in un][:60])
