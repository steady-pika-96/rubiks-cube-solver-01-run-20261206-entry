#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <limits.h>

#ifndef DEEP_MULT
#define DEEP_MULT 10
#endif
#ifndef TARGET
#define TARGET 14
#endif
#ifndef D1MAX
#define D1MAX 13
#endif
#ifndef DEEP_MIN_LEN
#define DEEP_MIN_LEN 19
#endif
#ifndef DEEP_ROUNDS
#define DEEP_ROUNDS 1
#endif
#ifndef INV_MULT
#define INV_MULT 2
#endif
#ifndef INV_MIN_LEN
#define INV_MIN_LEN 19
#endif
#ifndef OTHER_DIV
#define OTHER_DIV 10
#endif
#ifndef DEEP_D1_START
#define DEEP_D1_START 0
#endif
#ifndef DEEP_D1_MAX
#define DEEP_D1_MAX D1MAX
#endif
#ifndef CACHE_D1
#define CACHE_D1 8
#endif

/* Deterministic two-phase core, derived from cubejs 1.3.2 (MIT); see NOTICE. */
typedef struct { int cp[8], co[8], ep[12], eo[12]; } Cube;
static const int BASIC[6][40] = {
 {3,0,1,2,4,5,6,7, 0,0,0,0,0,0,0,0, 3,0,1,2,4,5,6,7,8,9,10,11, 0,0,0,0,0,0,0,0,0,0,0,0},
 {4,1,2,0,7,5,6,3, 2,0,0,1,1,0,0,2, 8,1,2,3,11,5,6,7,4,9,10,0, 0,0,0,0,0,0,0,0,0,0,0,0},
 {1,5,2,3,0,4,6,7, 1,2,0,0,2,1,0,0, 0,9,2,3,4,8,6,7,1,5,10,11, 0,1,0,0,0,1,0,0,1,1,0,0},
 {0,1,2,3,5,6,7,4, 0,0,0,0,0,0,0,0, 0,1,2,3,5,6,7,4,8,9,10,11, 0,0,0,0,0,0,0,0,0,0,0,0},
 {0,2,6,3,4,1,5,7, 0,1,2,0,0,2,1,0, 0,1,10,3,4,5,9,7,8,2,6,11, 0,0,0,0,0,0,0,0,0,0,0,0},
 {0,1,3,7,4,5,2,6, 0,0,1,2,0,0,2,1, 0,1,2,11,4,5,6,10,8,9,3,7, 0,0,0,1,0,0,0,1,0,0,1,1}
};
static const int MOVES2[10] = {0,1,2,4,7,9,10,11,13,16};
static const int PARITY_MOVE[2][18] = {
 {1,0,1,1,0,1,1,0,1,1,0,1,1,0,1,1,0,1},
 {0,1,0,0,1,0,0,1,0,0,1,0,0,1,0,0,1,0}
};
static const int N_TWIST=2187, N_FLIP=2048, N_FR=11880, N_S1=495, N_S2=24, N_CORN=20160, N_EDGE=20160;
static uint16_t *twistMove, *flipMove, *frMove, *sliceMove, *cornMove, *edgeMove, *urtoulMove, *ubtodfMove, *mergeMove;
static unsigned char *sliceTwist, *sliceFlip, *twistFlip, *pruneCorn, *pruneEdge;
static int IN_MOVES2[18], NEXT1[7][18], NNEXT1[7], NEXT2[7][10], NNEXT2[7];
static int BASE_NEXT1[7][18],BASE_NEXT2[7][10];
static uint32_t seededRandom(uint32_t*s){uint32_t x=*s;x^=x<<13;x^=x>>17;x^=x<<5;return *s=x;}
static void orderNext(uint32_t seed){
 memcpy(NEXT1,BASE_NEXT1,sizeof(NEXT1));memcpy(NEXT2,BASE_NEXT2,sizeof(NEXT2));if(!seed)return;
 for(int last=0;last<7;last++){
  for(int k=NNEXT1[last]-1;k>0;k--){int j=seededRandom(&seed)%(k+1),t=NEXT1[last][k];NEXT1[last][k]=NEXT1[last][j];NEXT1[last][j]=t;}
  for(int k=NNEXT2[last]-1;k>0;k--){int j=seededRandom(&seed)%(k+1),t=NEXT2[last][k];NEXT2[last][k]=NEXT2[last][j];NEXT2[last][j]=t;}
 }
}
static uint32_t orderSeed(int cube,int view,int deep){
#if defined(SEEDED_ORDER)||defined(SEEDED_DEEP)
#ifdef SEEDED_DEEP
 if(deep<2)return 0;
#endif
 uint32_t s=(cube+1)*0x9e3779b9U^(view+1)*0x85ebca6bU^(deep?0xc2b2ae35U:0);return s?s:1;
#else
 return 0;
#endif
}

static int factorial(int n) { int r=1; for(int i=2;i<=n;i++) r*=i; return r; }
static int Cnk(int n,int k) {
 if(n<k) return 0; if(k>n/2) k=n-k; int s=1;
 for(int i=n,j=1;i!=n-k;i--,j++) { s*=i; s/=j; } return s;
}
static void rotateLeft(int*a,int l,int r) { int t=a[l]; for(int i=l;i<r;i++) a[i]=a[i+1]; a[r]=t; }
static void rotateRight(int*a,int l,int r) { int t=a[r]; for(int i=r;i>l;i--) a[i]=a[i-1]; a[l]=t; }
static void identity(Cube*c) {
 memset(c,0,sizeof(*c)); for(int i=0;i<8;i++) c->cp[i]=i; for(int i=0;i<12;i++) c->ep[i]=i;
}
static void multiply(Cube*c,const int*m,int corners) {
 if(corners) {
  int cp[8],co[8]; for(int to=0;to<8;to++) { int from=m[to]; cp[to]=c->cp[from]; co[to]=(c->co[from]+m[8+to])%3; }
  memcpy(c->cp,cp,sizeof(cp)); memcpy(c->co,co,sizeof(co));
 } else {
  int ep[12],eo[12]; for(int to=0;to<12;to++) { int from=m[16+to]; ep[to]=c->ep[from]; eo[to]=(c->eo[from]+m[28+to])%2; }
  memcpy(c->ep,ep,sizeof(ep)); memcpy(c->eo,eo,sizeof(eo));
 }
}
/* type: 0 twist, 1 flip, 2 URFtoDLF, 3 URtoDF, 4 FRtoBR, 5 URtoUL, 6 UBtoDF. */
static void coordSet(Cube*c,int type,int index) {
 if(type==0) {
  int parity=0; for(int i=6;i>=0;i--) { int o=index%3; index/=3; c->co[i]=o; parity+=o; } c->co[7]=(3-parity%3)%3; return;
 }
 if(type==1) {
  int parity=0; for(int i=10;i>=0;i--) { int o=index%2; index/=2; c->eo[i]=o; parity+=o; } c->eo[11]=(2-parity%2)%2; return;
 }
 int corners=type==2, start=0,end=5,fromEnd=0;
 if(type==4) { start=8;end=11;fromEnd=1; } else if(type==5) end=2; else if(type==6) { start=3;end=5; }
 int maxOur=end-start,maxB=factorial(maxOur+1),maxAll=corners?7:11,our[12];
 for(int i=0;i<=maxOur;i++) our[i]=i+start;
 int b=index%maxB,a=index/maxB,*perm=corners?c->cp:c->ep;
 for(int i=0;i<=maxAll;i++) perm[i]=-1;
 for(int j=1;j<=maxOur;j++) { int k=b%(j+1); b/=j+1; while(k-->0) rotateRight(our,0,j); }
 int x=maxOur;
 if(fromEnd) {
  for(int j=0;j<=maxAll;j++) { int v=Cnk(maxAll-j,x+1); if(a-v>=0) { perm[j]=our[maxOur-x];a-=v;x--; } }
 } else {
  for(int j=maxAll;j>=0;j--) { int v=Cnk(j,x+1); if(a-v>=0) { perm[j]=our[x];a-=v;x--; } }
 }
}
static int coordGet(Cube*c,int type) {
 if(type==0) { int v=0;for(int i=0;i<=6;i++)v=3*v+c->co[i];return v; }
 if(type==1) { int v=0;for(int i=0;i<=10;i++)v=2*v+c->eo[i];return v; }
 int corners=type==2,start=0,end=5,fromEnd=0;
 if(type==4) {start=8;end=11;fromEnd=1;} else if(type==5) end=2; else if(type==6) {start=3;end=5;}
 int maxOur=end-start,maxB=factorial(maxOur+1),maxAll=corners?7:11,our[12],*perm=corners?c->cp:c->ep;
 for(int i=0;i<=maxOur;i++) our[i]=-1;
 int a=0,b=0,x=0;
 if(fromEnd) {
  for(int j=maxAll;j>=0;j--) if(start<=perm[j]&&perm[j]<=end) {a+=Cnk(maxAll-j,x+1);our[maxOur-x]=perm[j];x++;}
 } else {
  for(int j=0;j<=maxAll;j++) if(start<=perm[j]&&perm[j]<=end) {a+=Cnk(j,x+1);our[x]=perm[j];x++;}
 }
 for(int j=maxOur;j>=0;j--) {int k=0;while(our[j]!=start+j){rotateLeft(our,0,j);k++;}b=(j+1)*b+k;}
 return a*maxB+b;
}
static uint16_t* makeMoveTable(int type,int size) {
 int corners=type==0||type==2;uint16_t *table=malloc((size_t)size*18*sizeof(uint16_t)); Cube c;identity(&c);
 for(int i=0;i<size;i++) {
  coordSet(&c,type,i);
  for(int j=0;j<6;j++) {
   for(int k=0;k<3;k++) {multiply(&c,BASIC[j],corners);table[i*18+j*3+k]=coordGet(&c,type);}
   multiply(&c,BASIC[j],corners);
  }
 }
 return table;
}
static int nextPrune(int kind,int i,int m) {
 if(kind==0) {int slice=i%N_S1,twist=i/N_S1;return twistMove[twist*18+m]*N_S1+frMove[slice*24*18+m]/24;}
 if(kind==1) {int slice=i%N_S1,flip=i/N_S1;return flipMove[flip*18+m]*N_S1+frMove[slice*24*18+m]/24;}
 if(kind==4) {int twist=i/N_FLIP,flip=i%N_FLIP;return twistMove[twist*18+m]*N_FLIP+flipMove[flip*18+m];}
 int parity=i%2,slice=(i/2)%N_S2,c=i/2/N_S2;
 if(kind==2)return (cornMove[c*18+m]*N_S2+frMove[slice*18+m])*2+PARITY_MOVE[parity][m];
 return (edgeMove[c*18+m]*N_S2+frMove[slice*18+m])*2+PARITY_MOVE[parity][m];
}
static unsigned char* makePrune(int kind,int size,int phase2) {
 unsigned char*t=malloc(size);memset(t,255,size);t[0]=0;int done=1;
 for(int depth=0;done<size;depth++) for(int i=0;i<size;i++) if(t[i]==depth) {
  int count=phase2?10:18;for(int k=0;k<count;k++) {int m=phase2?MOVES2[k]:k,j=nextPrune(kind,i,m);if(j<0||j>=size){fprintf(stderr,"bad prune transition: kind=%d i=%d m=%d j=%d size=%d\n",kind,i,m,j,size);if(kind>=2)fprintf(stderr,"c=%d slice=%d parity=%d cnext=%d frnext=%d pnext=%d\n",i/2/N_S2,(i/2)%N_S2,i%2,(kind==2?cornMove:edgeMove)[(i/2/N_S2)*18+m],frMove[((i/2)%N_S2)*18+m],PARITY_MOVE[i%2][m]);exit(4);}if(t[j]==255){t[j]=depth+1;done++;}}
 }
 return t;
}
static unsigned char* finishPrune(unsigned char*t,int size){
#ifdef PACKTABLES
 unsigned char*p=malloc((size+1)/2);for(int i=0;i<size;i++){if(t[i]>15){fprintf(stderr,"prune distance does not fit nibble\n");exit(6);}if(i&1)p[i/2]|=t[i]<<4;else p[i/2]=t[i];}free(t);return p;
#else
 return t;
#endif
}
static int pruneAt(const unsigned char*t,int i){
#ifdef PACKTABLES
 int v=t[i/2];return i&1?v>>4:v&15;
#else
 return t[i];
#endif
}
static void initTables(void) {
 for(int m=0;m<18;m++)IN_MOVES2[m]=0;for(int k=0;k<10;k++)IN_MOVES2[MOVES2[k]]=1;
 for(int last=0;last<7;last++) {
  NNEXT1[last]=NNEXT2[last]=0;
  for(int face=0;face<6;face++)if(last==6||(face!=last&&face!=last-3))for(int p=0;p<3;p++)NEXT1[last][NNEXT1[last]++]=face*3+p;
  for(int k=0;k<10;k++){int face=MOVES2[k]/3;if(last==6||(face!=last&&face!=last-3))NEXT2[last][NNEXT2[last]++]=MOVES2[k];}
  }
  memcpy(BASE_NEXT1,NEXT1,sizeof(NEXT1));memcpy(BASE_NEXT2,NEXT2,sizeof(NEXT2));
  twistMove=makeMoveTable(0,N_TWIST);flipMove=makeMoveTable(1,N_FLIP);frMove=makeMoveTable(4,N_FR);
 sliceMove=malloc(N_S1*18*sizeof(uint16_t));for(int i=0;i<N_S1;i++)for(int m=0;m<18;m++)sliceMove[i*18+m]=frMove[i*24*18+m]/24;
 cornMove=makeMoveTable(2,N_CORN);edgeMove=makeMoveTable(3,N_EDGE);urtoulMove=makeMoveTable(5,1320);ubtodfMove=makeMoveTable(6,1320);
 mergeMove=malloc(336*336*sizeof(int));Cube a,b;
 for(int x=0;x<336;x++)for(int y=0;y<336;y++){
  coordSet(&a,5,x);coordSet(&b,6,y);int v=0;
  for(int i=0;i<8;i++)if(a.ep[i]!=-1){if(b.ep[i]!=-1){v=-1;break;}b.ep[i]=a.ep[i];}
  mergeMove[x*336+y]=v==-1?-1:coordGet(&b,3);
 }
 sliceTwist=finishPrune(makePrune(0,N_S1*N_TWIST,0),N_S1*N_TWIST);sliceFlip=finishPrune(makePrune(1,N_S1*N_FLIP,0),N_S1*N_FLIP);
#ifndef FAST
 twistFlip=finishPrune(makePrune(4,N_TWIST*N_FLIP,0),N_TWIST*N_FLIP);
#endif
 pruneCorn=finishPrune(makePrune(2,N_S2*N_CORN*2,1),N_S2*N_CORN*2);pruneEdge=finishPrune(makePrune(3,N_S2*N_EDGE*2,1),N_S2*N_EDGE*2);
}
static int flip0,twist0,slice0,fr0,parity0,corn0,urtoul0,ubtodf0;
static int path[64],bestPath[64],bestLen,stop,firstSearch,fullPrune,stopLength;
static int d1Start,d1Max=D1MAX;
static uint64_t spent,nodeBudget;
static int dist1(int flip,int twist,int slice,int limit){
#ifndef FAST
#ifdef HYBRID
 if(fullPrune){
#endif
 int c=pruneAt(twistFlip,N_FLIP*twist+flip);
#if DEEP_PRUNE == 2
 return c;
#elif DEEP_PRUNE == 3
 {int a=pruneAt(sliceFlip,N_S1*flip+slice);return a>c?a:c;}
#elif DEEP_PRUNE == 4
 {int b=pruneAt(sliceTwist,N_S1*twist+slice);return b>c?b:c;}
#else
 if(c>limit)return c;
#endif
#ifdef HYBRID
 }
#endif
#endif
 int a=pruneAt(sliceFlip,N_S1*flip+slice);if(a>limit)return a;int b=pruneAt(sliceTwist,N_S1*twist+slice);return a>b?a:b;
}
static int dist2(int edge,int corn,int fr,int parity,int limit){int a=pruneAt(pruneEdge,(N_S2*edge+fr)*2+parity);if(a>limit)return a;int b=pruneAt(pruneCorn,(N_S2*corn+fr)*2+parity);return a>b?a:b;}
static int phase2(int depth,int togo,int edge,int corn,int fr,int parity,int last){
 if(++spent>nodeBudget){stop=1;return 0;}if(togo==0)return dist2(edge,corn,fr,parity,0)==0;if(dist2(edge,corn,fr,parity,togo)>togo)return 0;
 for(int k=0;k<NNEXT2[last];k++){int m=NEXT2[last][k];path[depth]=m;
  if(phase2(depth+1,togo-1,edgeMove[edge*18+m],cornMove[corn*18+m],frMove[fr*18+m],PARITY_MOVE[parity][m],m/3))return 1;
  if(stop)return 0;
 }return 0;
}
static void startPhase2(int d1){
 int corn=corn0,fr=fr0,parity=parity0,urtoul=urtoul0,ubtodf=ubtodf0;
 for(int i=0;i<d1;i++){int m=path[i];corn=cornMove[corn*18+m];fr=frMove[fr*18+m];parity=PARITY_MOVE[parity][m];urtoul=urtoulMove[urtoul*18+m];ubtodf=ubtodfMove[ubtodf*18+m];}
  int edge=mergeMove[urtoul*336+ubtodf],last=d1==0?6:path[d1-1]/3,d2min=dist2(edge,corn,fr,parity,INT_MAX);
 if(firstSearch) {
  for(int d2=d2min;d1+d2<bestLen;d2++) {
   if(phase2(d1,d2,edge,corn,fr,parity,last)){bestLen=d1+d2;memcpy(bestPath,path,bestLen*sizeof(int));stop=1;return;}
   if(stop)return;
  }
 } else {
  for(int d2=bestLen-d1-1;d2>=d2min;d2--) {
    if(phase2(d1,d2,edge,corn,fr,parity,last)){bestLen=d1+d2;memcpy(bestPath,path,bestLen*sizeof(int));if(bestLen<=stopLength)stop=1;return;}
   if(stop)return;
  }
 }
}
static void phase1(int depth,int togo,int flip,int twist,int slice,int last){
 if(++spent>nodeBudget){stop=1;return;}if(togo==0){if(flip==0&&twist==0&&slice==0&&(depth==0||!IN_MOVES2[path[depth-1]]))startPhase2(depth);return;}
 if(dist1(flip,twist,slice,togo)>togo)return;
 for(int k=0;k<NNEXT1[last];k++){int m=NEXT1[last][k];path[depth]=m;
   phase1(depth+1,togo-1,flipMove[flip*18+m],twistMove[twist*18+m],sliceMove[slice*18+m],m/3);if(stop)return;
 }
}
static int solveCubeRange(Cube*c,int maxLength,uint64_t nodes,int first,int*out,uint64_t*used,uint32_t seed,int start1,int max1){
 orderNext(seed);flip0=coordGet(c,1);twist0=coordGet(c,0);fr0=coordGet(c,4);slice0=fr0/24;corn0=coordGet(c,2);urtoul0=coordGet(c,5);ubtodf0=coordGet(c,6);
 parity0=0;for(int i=7;i>=1;i--)for(int j=i-1;j>=0;j--)if(c->cp[j]>c->cp[i])parity0++;parity0%=2;
 bestLen=maxLength+1;spent=0;stop=0;firstSearch=first;nodeBudget=nodes;
 int d1=start1;for(d1=start1;d1<bestLen&&d1<=max1&&!stop;d1++)phase1(0,d1,flip0,twist0,slice0,6);
#ifdef DEBUG_D1
 fprintf(stderr,"search max=%d first=%d d1=%d best=%d nodes=%llu\n",maxLength,first,d1,bestLen,(unsigned long long)spent);
#endif
 *used=spent>nodes?nodes:spent;if(bestLen<=maxLength){memcpy(out,bestPath,bestLen*sizeof(int));return bestLen;}return -1;
}
static int solveCube(Cube*c,int maxLength,uint64_t nodes,int first,int*out,uint64_t*used,uint32_t seed){
 return solveCubeRange(c,maxLength,nodes,first,out,used,seed,0,D1MAX);
}
#ifdef POSTPROCESS
#ifdef BIGWINDOW
#define WINDOW_BFS_MAX 1000000
#define WINDOW_HASH_SIZE 1048576
#define WINDOW_DEPTH 5
#define WINDOW_SPLIT 4
#define WINDOW_SPAN 10
#else
#define WINDOW_BFS_MAX 65100
#define WINDOW_HASH_SIZE 131072
#define WINDOW_DEPTH 4
#define WINDOW_SPLIT 3
#define WINDOW_SPAN 8
#endif
typedef struct { Cube cube;uint32_t code;unsigned char len,last; } WindowNode;
static WindowNode windowNodes[WINDOW_BFS_MAX];
static int windowHash[WINDOW_HASH_SIZE],windowCount;
static void turnCube(Cube*c,int m){for(int k=0;k<=m%3;k++){multiply(c,BASIC[m/3],1);multiply(c,BASIC[m/3],0);}}
static uint64_t cubeHash(const Cube*c){
 const int*v=c->cp;uint64_t h=1469598103934665603ULL;
 for(int i=0;i<40;i++){h^=(unsigned)v[i];h*=1099511628211ULL;}
 return h;
}
static int windowLookup(const Cube*c){
 uint64_t h=cubeHash(c);int slot=h&(WINDOW_HASH_SIZE-1);
 for(;;){int at=windowHash[slot];if(at<0)return -1;if(!memcmp(&windowNodes[at].cube,c,sizeof(Cube)))return at;slot=(slot+1)&(WINDOW_HASH_SIZE-1);}
}
static void windowInsert(int at){
 uint64_t h=cubeHash(&windowNodes[at].cube);int slot=h&(WINDOW_HASH_SIZE-1);
 while(windowHash[slot]>=0)slot=(slot+1)&(WINDOW_HASH_SIZE-1);
 windowHash[slot]=at;
}
static void initWindows(void){
 if(windowCount)return;for(int i=0;i<WINDOW_HASH_SIZE;i++)windowHash[i]=-1;
 WindowNode*n=&windowNodes[0];identity(&n->cube);n->code=0;n->len=0;n->last=6;windowCount=1;windowInsert(0);
 for(int i=0;i<windowCount;i++){
  WindowNode*a=&windowNodes[i];if(a->len>=WINDOW_DEPTH)continue;
  for(int face=0;face<6;face++)if(a->last==6||(face!=a->last&&face!=a->last-3))for(int p=0;p<3;p++){
   if(windowCount>=WINDOW_BFS_MAX){fprintf(stderr,"window BFS overflow\n");exit(5);}
   int m=face*3+p,at=windowCount;WindowNode*b=&windowNodes[at];b->cube=a->cube;turnCube(&b->cube,m);
   if(windowLookup(&b->cube)>=0)continue;
   b->code=a->code*18+m;b->len=a->len+1;b->last=face;windowInsert(at);windowCount++;
  }
 }
}
static int decodeWindow(uint32_t code,int len,int*out){for(int i=len-1;i>=0;i--){out[i]=code%18;code/=18;}return len;}
static int optimizeWindow(const Cube*target,int oldLen,int*out){
 int best=oldLen,bestPath[WINDOW_SPAN];
 for(int qi=0;qi<windowCount&&windowNodes[qi].len<=WINDOW_SPLIT;qi++){
  WindowNode*q=&windowNodes[qi];Cube p=*target;int qpath[WINDOW_SPLIT],ppath[WINDOW_DEPTH];decodeWindow(q->code,q->len,qpath);
  for(int k=q->len-1;k>=0;k--){int m=qpath[k];turnCube(&p,(m/3)*3+(m%3==1?1:2-m%3));}
  int pi=windowLookup(&p);if(pi<0)continue;WindowNode*a=&windowNodes[pi];int len=a->len+q->len;if(len>=best)continue;
  decodeWindow(a->code,a->len,ppath);for(int k=0;k<a->len;k++)bestPath[k]=ppath[k];for(int k=0;k<q->len;k++)bestPath[a->len+k]=qpath[k];best=len;
 }
 if(best<oldLen)memcpy(out,bestPath,best*sizeof(int));return best<oldLen?best:-1;
}
static void postprocess(int*moves,int*length){
 initWindows();int len=*length;
 for(int pass=0;pass<8;pass++){
  int bestStart=-1,bestOld=0,bestNew=0,bestPath[WINDOW_SPAN];
  for(int start=0;start<len-3;start++)for(int span=4;span<=WINDOW_SPAN&&start+span<=len;span++){
   Cube target;identity(&target);for(int k=0;k<span;k++)turnCube(&target,moves[start+k]);int path[WINDOW_SPAN];
   int r=optimizeWindow(&target,span,path);if(r>=0&&(bestStart<0||span-r>bestOld-bestNew)){bestStart=start;bestOld=span;bestNew=r;memcpy(bestPath,path,r*sizeof(int));}
  }
  if(bestStart<0)break;
  for(int k=0;k<bestNew;k++)moves[bestStart+k]=bestPath[k];
  memmove(moves+bestStart+bestNew,moves+bestStart+bestOld,(len-bestStart-bestOld)*sizeof(int));len-=bestOld-bestNew;
 }
 *length=len;
}
#endif

typedef struct {
 Cube *cubes;
 int *shallowLen,*shallowPaths;
 int moves[64],len,bestView,easy;
 uint64_t total;
} Work;

int main(void){
 int n,v;uint64_t budget;if(scanf("%d%d%llu",&n,&v,(unsigned long long*)&budget)!=3)return 2;initTables();
 Work*work=calloc(n,sizeof(Work));
 for(int i=0;i<n;i++){
  Work*w=&work[i];w->cubes=malloc(v*sizeof(Cube));w->shallowLen=malloc(v*sizeof(int));w->shallowPaths=malloc(v*64*sizeof(int));w->len=-1;
  for(int j=0;j<v;j++){Cube*c=&w->cubes[j];for(int k=0;k<8;k++)scanf("%d",&c->cp[k]);for(int k=0;k<8;k++)scanf("%d",&c->co[k]);for(int k=0;k<12;k++)scanf("%d",&c->ep[k]);for(int k=0;k<12;k++)scanf("%d",&c->eo[k]);}
 }
 /* Get a fallback for every cube before spending deeper work, worst fallbacks first. */
 for(int i=0;i<n;i++){
  Work*w=&work[i];uint64_t used;
  for(int j=0;j<v;j++){
   int r=solveCube(&w->cubes[j],22,j==0?UINT64_MAX:300000,1,w->shallowPaths+j*64,&used,orderSeed(i,j,0));w->total+=used;w->shallowLen[j]=r;
   if((r>=0&&r<w->len)||(w->len<0&&r>=0)){w->len=r;memcpy(w->moves,w->shallowPaths+j*64,r*sizeof(int));w->bestView=j;}
  }
  if(w->len<0){fprintf(stderr,"no initial solution for cube %d\n",i);return 3;}
  w->easy=w->len<=18;
 }
 int order[n];for(int i=0;i<n;i++)order[i]=i;
 for(int i=1;i<n;i++){int x=order[i],j=i-1;while(j>=0&&work[order[j]].len<work[x].len){order[j+1]=order[j];j--;}order[j+1]=x;}
  for(int oi=0;oi<n;oi++){
   int i=order[oi];Work*w=&work[i];int candidate[64],cutoff=w->len+2,target=w->easy?14:TARGET;uint64_t used;
   int viewOrder[48];for(int j=0;j<v;j++)viewOrder[j]=j;
#ifdef RANKVIEWS
   for(int a=1;a<v;a++){int x=viewOrder[a],b=a-1,xl=w->shallowLen[x]<0?100:w->shallowLen[x];while(b>=0){int y=viewOrder[b],yl=w->shallowLen[y]<0?100:w->shallowLen[y];if(yl<=xl)break;viewOrder[b+1]=viewOrder[b];b--;}viewOrder[b+1]=x;}
#endif
   uint64_t deep=budget;
#ifdef SINGLEDEEP
  {
   int j=w->bestView;int r=solveCube(&w->cubes[j],w->len-1,deep*10,0,candidate,&used,orderSeed(i,j,1));w->total+=used;
   if(r>=0&&r<w->len){w->len=r;memcpy(w->moves,candidate,r*sizeof(int));w->bestView=j;}
  }
#else
#ifndef SKIPCONT
   for(int vj=0;vj<v&&w->len>target;vj++){
#ifdef RANKVIEWS
   int j=viewOrder[vj],primary=vj<6;
#else
   int j=vj,primary=j<6;
#endif
   if(primary||(w->shallowLen[j]>=0&&w->shallowLen[j]<=cutoff)){
   int maxLength=w->len-1;
#ifdef DIRECT18
   if(maxLength>18)maxLength=18;
#endif
    int r=solveCube(&w->cubes[j],maxLength,primary?deep:deep/OTHER_DIV,0,candidate,&used,orderSeed(i,j,1));w->total+=used;
   if(r>=0&&(w->shallowLen[j]<0||r<w->shallowLen[j]))w->shallowLen[j]=r;
   if(r>=0&&r<w->len){w->len=r;memcpy(w->moves,candidate,r*sizeof(int));w->bestView=j;}
   }
   }
#endif
#endif
#ifdef DEBUG_VIEWS
  fprintf(stderr,"cube %d best view %d len %d:",i,w->bestView,w->len);for(int j=0;j<v;j++)fprintf(stderr," %d:%d",j,w->shallowLen[j]);fprintf(stderr,"\n");
#endif
#ifdef DEEPBEST
  if(w->len>18&&w->len>=DEEP_MIN_LEN){
   int deepView=w->bestView;
#ifdef VIEW_ENV
   const char*viewEnv=getenv("FORCE_VIEW");if(viewEnv)deepView=atoi(viewEnv);
#endif
#ifdef DEEP_ASCEND
   int deepFirst=2;
#else
   int deepFirst=0;
#endif
   for(int round=0;round<DEEP_ROUNDS&&w->len>18;round++){
#ifdef DEEP_PROGRESS
    int deepLength=w->len-1;
#else
    int deepLength=18;
#endif
#ifdef HYBRID
    fullPrune=1;
#endif
#if defined(STOP18)
    stopLength=18;
#elif defined(STOP_IMPROVE)
    stopLength=deepLength;
#endif
    int r=solveCubeRange(&w->cubes[deepView],deepLength,budget*DEEP_MULT/DEEP_ROUNDS,deepFirst,candidate,&used,orderSeed(i,deepView,round==0?0:round+1),DEEP_D1_START,DEEP_D1_MAX);w->total+=used;
#if defined(STOP18)||defined(STOP_IMPROVE)
    stopLength=0;
#endif
#ifdef HYBRID
    fullPrune=0;
#endif
    if(r>=0&&r<w->len){w->len=r;memcpy(w->moves,candidate,r*sizeof(int));w->bestView=deepView;}
   }
  }
#endif
#ifdef DEEPINVERSE
  if(w->len>18&&w->len>=INV_MIN_LEN){
   int j=w->bestView<24?w->bestView+24:w->bestView-24;
#ifdef DEEP_PROGRESS
   int deepLength=w->len-1;
#else
   int deepLength=18;
#endif
#ifdef HYBRID
   fullPrune=1;
#endif
#ifdef STOP18
   stopLength=18;
#endif
   int r=solveCube(&w->cubes[j],deepLength,budget*INV_MULT,0,candidate,&used,orderSeed(i,j,1));w->total+=used;
#ifdef STOP18
   stopLength=0;
#endif
#ifdef HYBRID
   fullPrune=0;
#endif
   if(r>=0&&r<w->len){w->len=r;memcpy(w->moves,candidate,r*sizeof(int));w->bestView=j;}
  }
#endif
#ifdef DEEPVIEWS
  if(w->len>18){
   int deepOrder[48],dn=0;deepOrder[dn++]=w->bestView;
   for(int k=0;k<v;k++){
    int pick=-1;
    for(int j=0;j<v;j++)if(j!=w->bestView&&w->shallowLen[j]>=0){
     int usedBefore=0;for(int q=1;q<dn;q++)if(deepOrder[q]==j){usedBefore=1;break;}
     if(!usedBefore&&(pick<0||w->shallowLen[j]<w->shallowLen[pick]))pick=j;
    }
    if(pick<0)break;deepOrder[dn++]=pick;
   }
   for(int k=0;k<dn&&k<DEEPVIEWS&&w->len>18;k++){
    int j=deepOrder[k];
#ifdef DEEP_PROGRESS
    int deepLength=w->len-1;
#else
    int deepLength=18;
#endif
#ifdef HYBRID
    fullPrune=1;
#endif
#ifdef STOP18
    stopLength=18;
#endif
    int r=solveCube(&w->cubes[j],deepLength,budget*DEEP_MULT,0,candidate,&used,orderSeed(i,j,1));w->total+=used;
#ifdef STOP18
    stopLength=0;
#endif
#ifdef HYBRID
    fullPrune=0;
#endif
    if(r>=0&&r<w->len){w->len=r;memcpy(w->moves,candidate,r*sizeof(int));w->bestView=j;}
   }
  }
#endif
#ifdef REFINE18
  for(int j=0;j<v&&w->len>18;j++)if(j<6||(w->shallowLen[j]>=0&&w->shallowLen[j]<=cutoff)){
   int r=solveCube(&w->cubes[j],18,j<6?deep/5:deep/50,0,candidate,&used,orderSeed(i,j,1));w->total+=used;
   if(r>=0&&r<w->len){w->len=r;memcpy(w->moves,candidate,r*sizeof(int));w->bestView=j;}
  }
#endif
 }
 for(int i=0;i<n;i++){
  Work*w=&work[i];
#ifdef POSTPROCESS
  postprocess(w->moves,&w->len);
#endif
  printf("%d %d %llu",w->bestView,w->len,(unsigned long long)w->total);for(int k=0;k<w->len;k++)printf(" %d",w->moves[k]);printf("\n");
  free(w->cubes);free(w->shallowLen);free(w->shallowPaths);
 }
 fflush(stdout);free(work);return 0;
}
