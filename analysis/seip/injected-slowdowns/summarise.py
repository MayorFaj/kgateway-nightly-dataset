"""Summarise detect_injected output: caught / caught by chance / net / median nights to detection."""
import sys
from collections import defaultdict
N=['static','k=1.5','k=2','k=3','E-div .05','E-div .01','k=1.5 x3']
D=defaultdict(lambda:[[0,0,0,[0]*10] for _ in N])
for l in open(sys.argv[1]):
    if not l.startswith('INJ'):continue
    p=l.split();m=p[2].split('_')[0]
    for g in('all',m):
        for q,x in enumerate(p[6:]):
            if q==0 and m=='controller':continue   # restart has no fixed limit
            h,c,H=x.split(':');r=D[g,p[4]][q];r[0]+=int(h);r[1]+=int(c);r[2]+=int(p[5]);r[3]=[a+int(b) for a,b in zip(r[3],H.split(','))]
def md(H):
    t=sum(H);c=0
    for i,h in enumerate(H,1):
        c+=h
        if t and c>=t/2:return i
for k in sorted(D):
    print(*k,'|',' | '.join(f'{N[q]} {r[0]/r[2]:.0%} {r[1]/r[2]:.0%} net {(r[0]-r[1])/r[2]:.0%} d{md(r[3])}' for q,r in enumerate(D[k]) if r[2]))
