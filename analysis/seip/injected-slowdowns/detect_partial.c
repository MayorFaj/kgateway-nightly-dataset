/* Slowdowns that hit only some measurements: after the start night each value is slowed threefold with probability
   1/3 and left alone otherwise, like the occasional slow teardowns in the recorded data. Everything else (series,
   windows, detectors, hit and chance rules, default seed) is as in detect_injected.c.
   Compile with -DAGG=0 to track the nightly median or -DAGG=1 to track the nightly maximum.
   Usage: detect_partial PART OF TRIALS [SEED] < series.txt */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <stdint.h>
#define MAXN 200
#ifndef AGG
#define AGG 0
#endif
#define NIGHT(v,n) (AGG?mx(v,n):med(v,n))
static uint64_t S;
static double U(void){S^=S<<13;S^=S>>7;S^=S<<17;return (S>>11)*(1.0/9007199254740992.0);}
static int cmp(const void*a,const void*b){double x=*(double*)a,y=*(double*)b;return (x>y)-(x<y);}
static double med(const double*v,int n){double t[MAXN];memcpy(t,v,n*sizeof(double));qsort(t,n,sizeof(double),cmp);return n%2?t[n/2]:.5*(t[n/2-1]+t[n/2]);}
static double mx(const double*v,int n){double m=v[0];for(int i=1;i<n;i++)if(v[i]>m)m=v[i];return m;}
/* best split statistic, O(n^2) with incremental within/between sums */
static double qstat(const double*x,int n,int ms,int*bt){
  double tot=0,A=0,B,AB;for(int i=0;i<n;i++)for(int j=i+1;j<n;j++)tot+=fabs(x[i]-x[j]);
  B=tot;AB=0;double best=-1;*bt=-1;
  for(int t=1;t<n;t++){int p=t-1;double l=0,r=0;for(int i=0;i<p;i++)l+=fabs(x[p]-x[i]);for(int i=t;i<n;i++)r+=fabs(x[p]-x[i]);
    A+=l;B-=r;AB+=r-l;int m=t,k=n-t;if(m<ms||k<ms)continue;
    double e=2*AB/((double)m*k)-2*A/((double)m*m)-2*B/((double)k*k),q=(double)m*k/(m+k)*e;if(q>best){best=q;*bt=t;}}
  return best;}
static int ediv(const double*x,int n,double sig,int perms,int*cp){
  int s[MAXN],e[MAXN],ns=1,nc=0;s[0]=0;e[0]=n;
  while(1){double bq=-2;int bt=0,bi=-1;for(int i=0;i<ns;i++){if(e[i]-s[i]<6)continue;int t;double q=qstat(x+s[i],e[i]-s[i],3,&t);if(t>0&&q>bq){bq=q;bt=s[i]+t;bi=i;}}
    if(bi<0)break;int L=e[bi]-s[bi],c=0,t;double y[MAXN];memcpy(y,x+s[bi],L*sizeof(double));
    for(int p=0;p<perms;p++){for(int i=L-1;i>0;i--){int j=(int)(U()*(i+1));double z=y[i];y[i]=y[j];y[j]=z;}
      if(qstat(y,L,3,&t)>=bq-1e-12)c++; if((c+1.0)/(perms+1)>=sig)break;}
    if((c+1.0)/(perms+1)>=sig)break;cp[nc++]=bt;s[ns]=bt;e[ns]=e[bi];e[bi]=bt;ns++;}
  return nc;}
typedef struct{char b[16],m[40],r[8];double step,lim;int n,k[MAXN];char d[MAXN][12];double v[MAXN][8];}Ser;
static Ser X[32];
int main(int ac,char**av){
  int ns=0;while(scanf("%15s %39s %7s %lf %lf %d",X[ns].b,X[ns].m,X[ns].r,&X[ns].step,&X[ns].lim,&X[ns].n)==6){Ser*x=&X[ns++];
    for(int i=0;i<x->n;i++){scanf("%11s %d",x->d[i],&x->k[i]);for(int j=0;j<x->k[i];j++)scanf("%lf",&x->v[i][j]);}}
  int part=atoi(av[1]),of=atoi(av[2]),TR=atoi(av[3]);double KS[3]={1.5,2,3};
  for(int a=0;a<ns;a++){if(a%of!=part)continue;Ser*x=&X[a];int n=x->n;S=(ac>4?strtoull(av[4],0,10):20261222ULL)*2654435761ULL+a*7919ULL+1;for(int i=0;i<20;i++)U();
    double y0[MAXN];for(int i=0;i<n;i++)y0[i]=NIGHT(x->v[i],x->k[i]);
    /* E-divisive on unmodified data, night by night, both significance levels */
    static int c0[2][MAXN][MAXN],nc0[2][MAXN];
    for(int g=0;g<2;g++)for(int j=6;j<=n;j++)nc0[g][j]=ediv(y0,j,g?0.01:0.05,199,c0[g][j]);
    for(int g=0;g<2;g++){int rep[MAXN],nr=0;for(int j=14;j<=n;j++)for(int q=0;q<nc0[g][j];q++){int nw=1;for(int z=0;z<nr;z++)if(abs(rep[z]-c0[g][j][q])<=2)nw=0;
        if(nw){rep[nr++]=c0[g][j][q];printf("ONLINE %s %s %s sig=%s reported=%s at=%s\n",x->b,x->m,x->r,g?"0.01":"0.05",x->d[j-1],x->d[c0[g][j][q]]);}}
      printf("FULL %s %s %s sig=%s n=%d",x->b,x->m,x->r,g?"0.01":"0.05",n);for(int q=0;q<nc0[g][n];q++)printf(" %s",x->d[c0[g][n][q]]);printf("\n");}
    for(int z=0;z<1;z++){int hit[7]={0},ch[7]={0},H[7][11]={{0}};
      for(int t=0;t<TR;t++){int st=14+(int)(U()*(n-10-14+1));double v[MAXN][8],y[MAXN];
        for(int i=0;i<n;i++){for(int j=0;j<x->k[i];j++){double w=x->v[i][j];if(i>=st&&U()<1.0/3){double tr=w-U()*x->step,sl=tr*3;if(sl>w)w+=ceil((sl-w)/x->step-1e-9)*x->step;}v[i][j]=w;}y[i]=NIGHT(v[i],x->k[i]);}
        for(int o=0;o<2;o++){double*yy=o?y0:y;int f[7]={0};
          for(int i=st;i<st+10&&i<n;i++){
            if(x->lim>0&&!f[0])for(int j=0;j<x->k[i];j++)if((o?x->v[i][j]:v[i][j])>x->lim){f[0]=i-st+1;break;}
            double m7=med(yy+i-7,7);for(int q=0;q<3;q++)if(!f[1+q]&&yy[i]>KS[q]*m7)f[1+q]=i-st+1;
            if(!f[6]&&i>=st+2){double b=med(yy+i-9,7);if(yy[i]>1.5*b&&yy[i-1]>1.5*b&&yy[i-2]>1.5*b)f[6]=i-st+1;}
            for(int g=0;g<2;g++)if(!f[4+g]){int cp[MAXN],nc,*c;if(o){c=c0[g][i+1];nc=nc0[g][i+1];}else{if(i-st<2)continue;nc=ediv(y,i+1,g?0.01:0.05,199,cp);c=cp;}
              for(int q=0;q<nc;q++)if(abs(c[q]-st)<=2)f[4+g]=i-st+1;}}
          for(int q=0;q<7;q++)if(f[q]){if(o)ch[q]++;else{hit[q]++;H[q][f[q]]++;}}}}
      printf("INJ %s %s %s %.2f %d",x->b,x->m,x->r,3.0,TR);for(int q=0;q<7;q++){printf(" %d:%d:",hit[q],ch[q]);for(int h=1;h<=10;h++)printf("%d%s",H[q][h],h<10?",":"");}printf("\n");fflush(stdout);}
  }}
