# emit.py ROM OUT.h: writes guide_data.h: what the guide knows. Doors are read from the ROM by the game; here are the ways that events
# open, and which exits can be reached from each arrival point (worked out with the game's walking rules).
from gen import *
idx={}; order=[]
base=[]
for m in range(415):
    base.append(len(order)); order+= [e for e in byM[m]]
def cnd(c):
    if c.startswith('@'):
        if c=='@hub': return 0x4000|9
        if c.startswith('@m') and c not in ('@meat','@mog'): return 0x4000|int(c[2:],16)
        if c.startswith('@not'): return 0xc000|int(c[4:],16)
        return {'@locke':0x2000,'@terra':0x2001,'@sabin':0x2002,'@meat':0x2003,'@past':0x2004,'@tina':0x2010,'@cyan':0x2012,'@relm':0x2018,'@mog':0x201a,'@four':0x2020,'@fa':0x2022,'@fb':0x2023}[c]
    return 0x8000|int(c[:-2],16) if c.endswith('=0') else int(c,16)
o=['// Made by games/ff3/guide_tools/emit.py; do not edit.']
o.append('typedef struct { const char *what; u16 done[6], when[3], map; u8 x, y, how, who; } Step;   // conditions: flag, |8000 = clear, 4000 on map, C000 not on map, 2000 scenario')
o.append('enum { H_AIR = 1, H_FREE = 2, H_NEAR = 4, H_TEXT = 8, H_NPC = 16, H_HERE = 32, H_TALK = 64, H_SLEEP = 128 };')
o.append('static const Step steps[] = {')
SC={'@locke':'329=0','@terra':'32b=0','@sabin':'32a=0'}
for s in ST:
    d=[cnd(c) for c in s['done']]
    for c in s['when']:
        if c in SC: d.append(cnd(SC[c]))
    w_=[cnd(c) for c in s['when']]
    h=sum(v for k,v in (('A',1),('O',2),('C',4),('W',8),('H',32)) if k in s['o'])
    if any(t[:3]==(s['m'],s['x'],s['y']) for t in npc): h|=16
    # the words beside the red dot: SLEEP HERE, TALK HERE for a person, else GO HERE
    if s['what'].startswith(('Sleep','Rest')): h|=128
    elif h&16 and not (s['what'].startswith(('Read ','Take I','Take S','Take the f','Take the s','Take what','Take 4','Unlock','Search','Catch','Send','Down the','Dream: the','Go up','Go to','Leave','Cross','Choose','Stop','Fight','Beat','Escape','Climb')) and s['what'] not in ("Take the ferry in Nikeah","Stop the guards' leader")): h|=64
    L=[t for t in npc if t[0]==s['m']]; who=([i+16 for i,t in enumerate(L) if t[:3]==(s['m'],s['x'],s['y'])]+[0]*2)['2' in s['o']]      # the game's object number of that person
    assert len(d)<=6 and len(w_)<=3
    f=lambda l,n:'{ '+', '.join('0x%x'%v for v in (l+[0xffff]*n)[:n])+' }'
    o.append('    { "%s", %s, %s, 0x%x, %d, %d, %d, %d },'%(s['what'],f(d,6),f(w_,3),s['m'],s['x'],s['y'],h,who))
o.append('};\n// ways that are not doors: map, x, y, to map, x, y, up to four flags (|8000 = must be clear)')
o.append('typedef struct { u16 m; u8 x, y; u16 d; u8 dx, dy; u16 c[4]; } Way;\nstatic const Way ways[] = {')
for e in order:
    if e['k'] in 'TX':
        c=[(f|(0 if v else 0x8000)) for f,v in e['c']]; assert len(c)<=4,e
        o.append('    { 0x%x, %d, %d, 0x%x, %d, %d, { %s } },'%(e['m'],e['x'],e['y'],e['d'],e['dx'],e['dy'],', '.join('0x%x'%v for v in (c+[0xffff]*4)[:4])))
o.append('};')
def arrt(name,ty,v,f='%d',per=24):
    o.append('static const %s %s[%d] = {'%(ty,name,len(v)))
    for i in range(0,len(v),per): o.append('    '+' '.join((f%x)+',' for x in v[i:i+per]))
    o.append('};')
o.append('// exits of a map, in order: short doors, long doors, ways, then the goals of the steps on it')
arrt('exit_base','u16',base+[len(order)])
o.append('// the arrival point behind each exit (0xFFFF: a goal), second one for the way back to the World of Ruin')
arrt('leads','u16',[e['to'][0] if e.get('to') else 0xffff for e in order])
r_=[(i,e['to'][1]) for i,e in enumerate(order) if e.get('to') and e['to'][1]!=e['to'][0]]
arrt('leads_ruin','u16',[v for p in r_ for v in p])
o.append('// arrival points: the map, and the exits that can be walked to (bit = place in the order above)')
arrt('at_map','u16',[s[0] for s in setl])
o.append('static const u64 at_exits[%d] = {'%len(setl))
for i in range(0,len(setl),8): o.append('    '+' '.join('0x%xull,'%s[1] for s in setl[i:i+8]))
o.append('};')
o.append('// exits of the two worlds that can be walked to from a place where the airship can land')
M_=[]
for wd in (0,1):
    ex=byM[wd]; tl=lambda e:[((e['x']+(0 if e.get('v') else k))&255,(e['y']+(k if e.get('v') else 0))&255) for k in range(e.get('n',1))]
    stop={t for e in ex if e['k'] in 'DL' for t in tl(e)}; C=comp(wd,stop=stop)
    good={c for (x,y),c in C.items() if not wp(wd,WL[wd][y*256+x])&2}; m=0
    for i,e in enumerate(ex):
        if any(C.get(((x+a)&255,(y+b)&255)) in good for x,y in tl(e) for a,b in ((0,0),(1,0),(-1,0),(0,1),(0,-1))) or (e['k']=='X' and e['d'] in (6,0xb)): m|=1<<i
        else: print('no landing',wd,i,{k:v for k,v in e.items() if k in('k','x','y','d')})
    M_.append(m)
o.append('static const u64 air_exits[2] = { 0x%xull, 0x%xull };'%tuple(M_))
open(sys.argv[2],'w').write('\n'.join(o)+'\n')
print(len(order),len(setl),len(r_))
