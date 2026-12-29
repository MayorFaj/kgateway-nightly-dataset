"""95% intervals that resample the 16 series, not the trials."""
import sys,random
N=['static','k=1.5','k=2','k=3','E-div .05','E-div .01','k=1.5 x3']
R={}
for l in open(sys.argv[1]):
    if l.startswith('INJ'):
        p=l.split();R.setdefault(p[4],[]).append([None if q==0 and p[2].startswith('controller') else ((int(x.split(':')[0])-int(x.split(':')[1]))/int(p[5]),int(x.split(':')[1])/int(p[5])) for q,x in enumerate(p[6:])])
def ci(v):
    random.seed(1);b=sorted(sum(random.choices(v,k=len(v)))/len(v) for _ in range(20000));return f'{sum(v)/len(v):.0%} ({b[500]:.0%} to {b[19499]:.0%})'
for z,S in R.items():
    for q in range(7):print(z,N[q],ci([s[q][0] for s in S if s[q]]),'chance',ci([s[q][1] for s in S if s[q]]))
    print(z,'E-div .01 minus k=1.5',ci([s[5][0]-s[1][0] for s in S]),'| chance diff',ci([s[5][1]-s[1][1] for s in S]),'| E.01-x3',ci([s[5][0]-s[6][0] for s in S]))
