// Path tracer for the hero image. Units are meters; the camera looks along +z.
// ./render city out.pgm windows.json SPP   |   ./render car out.pgm (-1|1) SPP
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <pthread.h>
typedef struct{float x,y,z;}V;
static V v(float x,float y,float z){V r={x,y,z};return r;}
static V add(V a,V b){return v(a.x+b.x,a.y+b.y,a.z+b.z);}static V sub(V a,V b){return v(a.x-b.x,a.y-b.y,a.z-b.z);}
static V mul(V a,float s){return v(a.x*s,a.y*s,a.z*s);}static float dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
static V norm(V a){return mul(a,1/sqrtf(dot(a,a)));}static V refl(V d,V n){return sub(d,mul(n,2*dot(d,n)));}
static float cl(float x,float a,float b){return x<a?a:x>b?b:x;}static float ss(float a,float b,float x){x=cl((x-a)/(b-a),0,1);return x*x*(3-2*x);}
static float hsh(int x,int y,int z){unsigned h=x*374761393u+y*668265263u+z*2147483647u;h=(h^(h>>13))*1274126177u;return ((h^(h>>16))&0xffffff)/16777216.f;}
static float noise(V p){int i=floorf(p.x),j=floorf(p.y),k=floorf(p.z);float a=p.x-i,b=p.y-j,c=p.z-k,r=0;a=a*a*(3-2*a);b=b*b*(3-2*b);c=c*c*(3-2*c);
 for(int n=0;n<8;n++)r+=hsh(i+(n&1),j+(n>>1&1),k+(n>>2))*((n&1)?a:1-a)*((n>>1&1)?b:1-b)*((n>>2)?c:1-c);return r;}
static float fbm(V p){float s=0,a=.5;for(int i=0;i<5;i++){s+=a*noise(p);p=mul(p,2.03f);a*=.5f;}return s;}
typedef struct{unsigned s;}R;static float rnd(R*r){r->s^=r->s<<13;r->s^=r->s>>17;r->s^=r->s<<5;return (r->s&0xffffff)/16777216.f;}
static V cosdir(V n,R*r){float z=1-2*rnd(r),a=6.2831853f*rnd(r),q=sqrtf(1-z*z);return norm(add(n,v(q*cosf(a)*.999f,q*sinf(a)*.999f,z*.999f)));}
enum{CSSW=1120,CSSH=560,HOR=374};static const float F=1000,CAMY=14,DECK=8;static int CAR=0;

static float sky(V d){ // night sky with city glow, broken cloud and a soft moonlit side behind the camera
  float e=fmaxf(d.y,0),g=.26f*expf(-e*9.f)+.035f*expf(-e*2.6f)+.003f;
  if(e>.004f){V q=v(d.x/(e+.16f)*1.1f+3,d.z/(e+.16f)*1.1f,2);float c=ss(.42f,.78f,fbm(q));g*=.72f+1.0f*c;}
  float k=dot(d,norm(v(-.62f,.42f,-.66f)));g+=.80f*expf(-(1-k)*7.f);
  if(CAR){float t=dot(d,norm(v(.15f,1,-.35f)));g=g*.9f+1.15f*expf(-(1-t)*5);}
  return g;}

typedef struct{int type,mat,np;V c,h;float bay,fl,alb,emit;V n[10];float d[10];V lo,hi;int win;}P;
enum{CONC,CURTAIN,PUNCH,BAND,LEAF,LAMP,GLOW};static P S[900];static int NS=0;
static P*box(float px,float z,float w,float dep,float y0,float H,int mat,float bay,float fl,float alb){P*p=&S[NS++];memset(p,0,sizeof*p);
 p->c=v((px-560)/F*z,y0,z+dep/2);p->h=v(w/2,H,dep/2);p->mat=mat;p->bay=bay;p->fl=fl;p->alb=alb;p->lo=v(p->c.x-w/2,y0,z);p->hi=v(p->c.x+w/2,y0+H,z+dep);p->win=mat==CURTAIN||mat==PUNCH||mat==BAND;return p;}
static void cut(P*p,float nx,float ny,float nz,V at){V n=norm(v(nx,ny,nz));p->n[p->np]=n;p->d[p->np++]=dot(n,at);}
static P*ell(float x,float y,float z,V h,int mat,float alb){P*p=&S[NS++];memset(p,0,sizeof*p);p->type=1;p->c=v(x,y,z);p->h=h;p->mat=mat;p->alb=alb;p->lo=sub(p->c,h);p->hi=add(p->c,h);return p;}
static P*cyl(float x,float y,float z,float r,float H,int mat,float alb){P*p=&S[NS++];memset(p,0,sizeof*p);p->type=2;p->c=v(x,y,z);p->h=v(r,H,r);p->mat=mat;p->alb=alb;p->lo=v(x-r,y,z-r);p->hi=v(x+r,y+H,z+r);return p;}
static float X(float px,float z){return (px-560)/F*z;}

static void scene(void){P*p;float z;
 // The Independent: four offset blocks and an open crown
 z=720;box(104,z+3,38,34,0,58,CURTAIN,3.8f,4,.34f);box(110,z,38,36,59.5f,46,CURTAIN,3.8f,4,.30f);box(101,z+2,38,36,107,46,CURTAIN,3.8f,4,.34f);box(108,z,38,36,154.5f,44,CURTAIN,3.8f,4,.30f);
 box(107,z+4,32,28,58,140,CONC,0,0,.12f);for(int i=0;i<9;i++)box(84.5f+i*5.9f,z+1,1.3f,30,198.5f,13,CONC,0,0,.5f);box(108,z+1,38,30,210,1.6f,CONC,0,0,.5f);
 box(38,650,38,40,0,92,PUNCH,4.4f,4,.42f);box(180,690,36,34,0,128,BAND,4.5f,4,.4f);
 // Block 185: the sail
 z=660;p=box(258,z,60,40,0,184,CURTAIN,3.4f,4.1f,.24f);{float x0=-30,H=184;for(int i=0;i<9;i++){float t=(i+.5f)/9*1.45f;V at=v(x0+4+56*cosf(t),H*sinf(t)/sinf(1.45f),0);cut(p,cosf(t)/56,sinf(t)/H,0,at);}}
 box(330,700,34,34,0,142,PUNCH,4.2f,4,.5f);box(357,760,26,30,0,176,CURTAIN,3.9f,4,.26f);
 // Sixth and Guadalupe
 z=850;box(384,z,36,44,0,214,CURTAIN,4.4f,4.2f,.3f);box(399,z+4,32,40,0,256,CURTAIN,4.4f,4.2f,.27f);box(399,z+8,26,30,256,8,CONC,0,0,.4f);
 // The Austonian: rounded shaft with a sloped lantern top
 z=650;p=box(462,z,36,34,0,206,CURTAIN,3.6f,4,.36f);for(int i=0;i<4;i++){float a=.35f+i*.32f;V at=v(18*sinf(a),0,-17*cosf(a)*1.0f);cut(p,sinf(a),0,-cosf(a),mul(at,1.03f));at.x=-at.x;cut(p,-sinf(a),0,-cosf(a),mul(at,1.03f));}cut(p,-.34f,1,0,v(0,197,0));
 // Capitol, floodlit
 z=900;{float x=X(550,z);P*q;box(550,z,92,40,0,27,PUNCH,4.6f,8,.6f)->win=0;S[NS-1].emit=.16f;box(550,z-6,30,20,0,31,PUNCH,3.6f,9,.65f)->win=0;S[NS-1].emit=.24f;
  q=box(550,z-7,30,14,31,7,CONC,0,0,.65f);cut(q,.42f,1,0,v(0,7,0));cut(q,-.42f,1,0,v(0,7,0));q->emit=.3f;
  float cz=z+20;cyl(x,27,cz,15.5f,8,CONC,.6f)->emit=.26f;q=cyl(x,35,cz,12.5f,17,GLOW,.65f);q->emit=.42f;cyl(x,52,cz,13.6f,1.8f,CONC,.65f)->emit=.5f;cyl(x,53.8f,cz,11.2f,6,GLOW,.6f)->emit=.36f;
  ell(x,59,cz,v(11.6f,17.5f,11.6f),GLOW,.6f)->emit=.34f;cyl(x,75,cz,2.7f,7,GLOW,.7f)->emit=.6f;ell(x,82,cz,v(2.7f,3,2.7f),CONC,.7f)->emit=.45f;cyl(x,84,cz,.55f,6,CONC,.6f)->emit=.4f;}
 // Frost Bank Tower: stepped glass with a folded crown
 z=690;box(646,z,50,46,0,96,CURTAIN,3.6f,4,.4f);box(646,z+3,40,40,96,30,CURTAIN,3.6f,4,.42f);
 for(int i=0;i<4;i++){float sx=i&1?1:-1,sz=i&2?1:-1;p=box(646+sx*12.6f/z*F*1.0f*.8f,z+3+(sz>0?20:0),20,20,126,26,GLOW,0,0,.5f);p->emit=.34f;p->win=0;cut(p,sx,.42f,0,v(sx*10,0,0));cut(p,-sx,.95f,0,v(-sx*4,20,0));cut(p,0,.42f,sz,v(0,0,sz*10));}
 p=box(646,z+12,22,22,126,37,GLOW,0,0,.5f);p->emit=.5f;cut(p,1,.32f,0,v(11,3,0));cut(p,-1,.32f,0,v(-11,3,0));cut(p,0,.32f,-1,v(0,3,-11));cut(p,0,.32f,1,v(0,3,11));
 box(596,610,24,30,0,64,PUNCH,4,4,.5f);
 box(712,680,40,40,0,118,BAND,4.6f,4,.45f);box(755,740,26,30,0,150,PUNCH,4.2f,4,.42f);
 // UT Tower
 z=900;box(795,z,17,17,0,92,PUNCH,3.4f,5,.6f)->emit=.05f;p=box(795,z+1,15,15,92,13,GLOW,0,0,.65f);p->emit=.5f;p=box(795,z+2,12,12,105,14,CONC,0,0,.6f);p->emit=.36f;for(int i=0;i<2;i++){float s=i?1:-1;cut(p,s,.42f,0,v(s*6,0,0));cut(p,0,.42f,s,v(0,0,s*6));}
 // Fairmont, then Waterline with its setbacks
 box(843,730,46,30,0,168,CURTAIN,4.2f,4,.33f);cyl(X(843,730),168,745,.5f,34,CONC,.5f);
 z=900;box(906,z,56,40,0,96,CURTAIN,4.4f,4.2f,.34f);p=box(909,z+2,48,38,96,130,CURTAIN,4.4f,4.2f,.3f);cut(p,-1,.05f,0,v(-22,0,0));p=box(913,z+4,40,34,226,78,CURTAIN,4.4f,4.2f,.33f);cut(p,-.5f,1,0,v(0,68,0));
 box(968,700,38,36,0,132,PUNCH,4.2f,4,.48f);box(1010,660,34,34,0,98,CURTAIN,4,4,.3f);p=box(1052,690,36,36,0,124,BAND,4.4f,4,.42f);cut(p,.35f,1,0,v(0,117,0));box(1097,640,34,36,0,80,PUNCH,4.2f,4,.46f);
 // Distant filler, low waterfront blocks, trees and shore lamps
 for(int i=0;i<44;i++){float q=hsh(i,1,7),w=26+30*hsh(i,2,7);z=1150+500*hsh(i,3,7);box(-30+i*27+10*q,z,w,40,0,60+110*hsh(i,4,7),i%3?BAND:PUNCH,5,4.2f,.4f)->win=0;}
 for(int i=0;i<30;i++){z=440+90*hsh(i,5,7);float px=-20+i*40+18*hsh(i,6,7);if(px>505&&px<590)continue;box(px,z,22+20*hsh(i,8,7),30,0,14+20*hsh(i,9,7),i%2?PUNCH:BAND,4,4,.5f)->win=0;}
 for(int i=0;i<230;i++){z=338+75*hsh(i,11,7);float r=3.2f+3.6f*hsh(i,12,7);ell(X(-30+i*5.1f+9*hsh(i,13,7),z),1+r*.85f,z,v(r*1.15f,r,r*1.1f),LEAF,.07f);}
 for(int i=0;i<26;i++){z=334;ell(X(8+i*44+14*hsh(i,14,7),z),4.6f,z,v(.33f,.33f,.33f),LAMP,1)->emit=9;}
 // Bridge deck: road, far curb and rail, lamp posts, near edge
 p=box(560,31.4f,90,9.6f,DECK-3,3,CONC,0,0,.13f);p->win=0;box(560,39.6f,90,.5f,DECK,.42f,CONC,0,0,.42f);
 box(560,40.0f,90,.07f,DECK+1.02f,.07f,CONC,0,0,.5f);box(560,40.0f,90,.04f,DECK+.72f,.04f,CONC,0,0,.4f);for(int i=0;i<34;i++)box(560+(i-16.5f)*36,40.0f,.07f,.07f,DECK,1.05f,CONC,0,0,.45f);
 for(int i=0;i<3;i++){float px=170+i*390;box(px,40.4f,.16f,.16f,DECK,3.7f,CONC,0,0,.2f);ell(X(px,40.4f),DECK+3.95f,40.48f,v(.13f,.15f,.13f),LAMP,1)->emit=6;}
}
static int hitP(const P*p,V o,V d,float*T,V*N){
 float t0=1e-3f,t1=*T;V n=v(0,0,0);const float*O=&o.x,*D=&d.x,*L=&p->lo.x,*H=&p->hi.x;
 for(int a=0;a<3;a++){float i=1/D[a],a0=(L[a]-O[a])*i,a1=(H[a]-O[a])*i,s=-1;if(a0>a1){float q=a0;a0=a1;a1=q;s=1;}if(a0>t0){t0=a0;n=v(a==0?s:0,a==1?s:0,a==2?s:0);}if(a1<t1)t1=a1;if(t0>t1)return 0;}
 V l=sub(o,p->c);
 if(p->type==0){for(int i=0;i<p->np;i++){float q=dot(p->n[i],d),e=p->d[i]-dot(p->n[i],l);if(fabsf(q)<1e-7f){if(e<0)return 0;continue;}float t=e/q;if(q<0){if(t>t0){t0=t;n=p->n[i];}}else if(t<t1)t1=t;if(t0>t1)return 0;}
  if(n.x==0&&n.y==0&&n.z==0)return 0;*T=t0;*N=n;return 1;}
 if(p->type==1){V a=v(l.x/p->h.x,l.y/p->h.y,l.z/p->h.z),b=v(d.x/p->h.x,d.y/p->h.y,d.z/p->h.z);float A=dot(b,b),B=dot(a,b),C=dot(a,a)-1,q=B*B-A*C;if(q<0)return 0;float t=(-B-sqrtf(q))/A;if(t<1e-3f||t>*T)return 0;
  V h=add(a,mul(b,t));n=norm(v(h.x/p->h.x,h.y/p->h.y,h.z/p->h.z));
  if(p->mat==LEAF){V w=add(o,mul(d,t));float k=-dot(n,d);if(noise(mul(w,.62f))*.55f+noise(mul(w,1.6f))*.45f>k*1.1f+.12f)return 0;n=norm(add(n,mul(v(noise(mul(w,.9f))-.5f,noise(mul(w,1.1f))-.3f,noise(mul(w,1.3f))-.5f),3.2f)));}
  *T=t;*N=n;return 1;}
 float A=d.x*d.x+d.z*d.z,B=l.x*d.x+l.z*d.z,C=l.x*l.x+l.z*l.z-p->h.x*p->h.x,q=B*B-A*C;if(q<0)return 0;q=sqrtf(q);float a0=(-B-q)/A,a1=(-B+q)/A;
 if(a0>t0){t0=a0;n=norm(v(l.x+d.x*t0,0,l.z+d.z*t0));}if(a1<t1)t1=a1;if(t0>t1||(n.x==0&&n.y==0&&n.z==0))return 0;*T=t0;*N=n;return 1;}
static int hit(V o,V d,float*T,V*N){int k=-1;for(int i=0;i<NS;i++)if(hitP(&S[i],o,d,T,N))k=i;return k;}

static float city(V o,V d,R*r,float*alpha){float L=0,w=1;
 for(int b=0;b<5;b++){float T=1e9f;V N;int k=hit(o,d,&T,&N);
  float tw=d.y<0?-o.y/d.y:1e9f;
  if(tw<T&&tw>1e-3f){V p=add(o,mul(d,tw));
   if(p.z<333){ // lake
    float a=.035f+.02f*noise(mul(p,.05f));V q=v(p.x*.55f,p.z*.35f,1);V n=norm(v((noise(q)-.5f+.6f*(noise(mul(q,3.1f))-.5f))*a*1.5f,1,(noise(add(q,v(40,9,3)))-.5f+.8f*(rnd(r)-.5f))*a*3));
    float c=fabsf(dot(d,n)),f=.03f+.97f*powf(1-c,5);w*=cl(f*1.15f,0,.92f);d=refl(d,n);if(d.y<.001f)d.y=.001f;d=norm(d);o=add(p,v(0,.02f,0));continue;}
   L+=w*.02f;break;}
  if(k<0){L+=w*sky(d);break;}
  P*p=&S[k];V h=add(o,mul(d,T));if(b==0||w>.3f){float hz=1-expf(-T/4200);L+=w*hz*(.16f*expf(-h.y/110)+.018f);w*=1-hz;}
  if(p->mat==LAMP){L+=w*(b==0?p->emit:fminf(p->emit,b==1?4:0));break;}
  V l=sub(h,p->c);float alb=p->alb,mir=0;V n=N;
  if(p->emit){float up=.55f+.45f*fabsf(N.z);float g=p->emit*up;if(p->mat==GLOW){float a=p->type?atan2f(l.x,l.z)*p->h.x:l.x;float s=fabsf(a/2.1f-roundf(a/2.1f));g*=p->type==1?.72f+.4f*ss(.1f,.3f,s)*1.0f:.5f+.75f*ss(.12f,.28f,s);g*=p->type==1?1-.35f*(l.y/p->h.y):1;}L+=w*g;}
  if(p->mat==CONC&&p->h.x>40&&N.y>.5f){ // road surface
   alb=.075f+.05f*noise(mul(h,9))+.03f*noise(mul(h,1.3f));float zz=h.z;if(fabsf(zz-38.6f)<.06f)alb=.55f;if(fabsf(zz-33.6f)<.06f&&fmodf(h.x+300,4)<2)alb=.5f;
   for(int i=0;i<3;i++){V q=sub(v(X(170+i*390,40.4f),DECK+3.95f,40.2f),h);float r2=dot(q,q);L+=w*alb*5.5f*q.y/sqrtf(r2)/r2;}
   if(rnd(r)<.10f)mir=1;n=norm(add(N,mul(v(rnd(r)-.5f,0,rnd(r)-.5f),.12f)));}
  if((p->mat==CURTAIN||p->mat==PUNCH||p->mat==BAND)&&fabsf(N.y)<.6f){
   float u=fabsf(N.x)>.75f?l.z:l.x,fu=u/p->bay-floorf(u/p->bay),fv=l.y/p->fl-floorf(l.y/p->fl);int iu=floorf(u/p->bay),iv=floorf(l.y/p->fl);int gl;
   if(p->mat==CURTAIN)gl=fu>.05f&&fu<.95f&&fv>.20f&&fabsf(fu-.5f)>.02f;else if(p->mat==PUNCH)gl=fu>.2f&&fu<.8f&&fv>.24f&&fv<.82f&&fabsf(fu-.5f)>.025f;else gl=fv>.38f&&fv<.92f&&fu>.03f;
   if(iv%14==13&&p->mat!=PUNCH)gl=0;
   if(gl){float c=fabsf(dot(d,N));float f=(p->mat==CURTAIN?.42f:.22f)+.55f*powf(1-c,4);f*=.8f+.4f*hsh(iu,iv,k);
     if(rnd(r)<f){mir=1;n=norm(add(N,v((hsh(iu,iv,k+9)-.5f)*.035f,(hsh(iu,iv,k+5)-.5f)*.03f,0)));}else alb=.03f+.05f*(hsh(iu,iv,k+3)>.7f);}
   else if(p->mat==CURTAIN&&fv<.2f)alb*=.7f;}
  o=add(h,mul(N,.01f));
  if(mir){d=refl(d,n);if(dot(d,N)<0)d=refl(d,N);w*=.95f;}else{w*=alb;d=cosdir(n,r);if(dot(d,N)<0)d=sub(d,mul(N,2*dot(d,N)));
    if(b==0&&h.z<420&&h.z>300){L+=w*.35f*expf(-h.y/5);} }
  if(w<.01f)break;}
 return L;}

// ---- Robotaxi: a white electric SUV as a signed distance field, front along +x, near side at -z
static float DIRX=1;static float smin(float a,float b,float k){float h=fmaxf(k-fabsf(a-b),0)/k;return fminf(a,b)-h*h*k*.25f;}static float smax(float a,float b,float k){return -smin(-a,-b,k);}
static float poly(const float(*q)[2],int n,float x,float y){float d=1e9f,s=1;for(int i=0,j=n-1;i<n;j=i++){float ex=q[j][0]-q[i][0],ey=q[j][1]-q[i][1],wx=x-q[i][0],wy=y-q[i][1],t=cl((wx*ex+wy*ey)/(ex*ex+ey*ey),0,1),bx=wx-ex*t,by=wy-ey*t;d=fminf(d,bx*bx+by*by);int a=y>=q[i][1],b=y<q[j][1],c=ex*wy>ey*wx;if((a&&b&&c)||(!a&&!b&&!c))s=-s;}return s*sqrtf(d);}
static const float LO[][2]={{-2.12f,.34f},{-2.24f,.50f},{-2.27f,.80f},{-2.20f,1.02f},{-1.95f,1.08f},{-.6f,1.05f},{.95f,1.03f},{1.55f,.98f},{2.02f,.88f},{2.24f,.74f},{2.28f,.52f},{2.18f,.34f}};
static const float UP[][2]={{-2.08f,1.0f},{-1.72f,1.38f},{-1.40f,1.50f},{-.8f,1.575f},{-.1f,1.585f},{.35f,1.53f},{.72f,1.38f},{1.36f,1.0f}};
static const float GW[][2]={{-1.62f,1.13f},{-1.32f,1.385f},{-.8f,1.47f},{-.1f,1.48f},{.30f,1.43f},{.58f,1.33f},{.93f,1.10f}};
static const float WX[2]={-1.46f,1.48f};
static float bx(V p,V c,V h,float r){V q=v(fabsf(p.x-c.x)-h.x+r,fabsf(p.y-c.y)-h.y+r,fabsf(p.z-c.z)-h.z+r);V m=v(fmaxf(q.x,0),fmaxf(q.y,0),fmaxf(q.z,0));return sqrtf(dot(m,m))+fminf(fmaxf(q.x,fmaxf(q.y,q.z)),0)-r;}
static float cy(V p,V c,float r,float h){float a=hypotf(p.x-c.x,p.z-c.z)-r+.02f,b=fabsf(p.y-c.y)-h+.02f;return fminf(fmaxf(a,b),0)+hypotf(fmaxf(a,0),fmaxf(b,0))-.02f;}
static float car(V p,int*m){float az=fabsf(p.z),ends=ss(1.35f,2.35f,fabsf(p.x));
 float hw=.945f-.17f*ends*ends-.05f*ss(.55f,.25f,p.y)+.018f*ss(.72f,.86f,p.y)-.03f*expf(-(p.y-.62f)*(p.y-.62f)/.012f);
 float a=smax(poly(LO,12,p.x,p.y)-.04f,az-hw,.16f);
 float gw=.90f-.42f*fmaxf(p.y-1.0f,0)-.10f*ss(.4f,1.5f,fabsf(p.x+.2f));float b=smax(poly(UP,8,p.x,p.y)-.03f,az-gw,.12f);
 float d=smin(a,b,.07f);int M=0;
 for(int i=0;i<2;i++){float r=hypotf(p.x-WX[i],p.y-.365f);float ar=fmaxf(r-.415f,.55f-az);d=smax(d,-ar,.03f);
  float t=hypotf(fmaxf(r-.325f,0),fmaxf(fabsf(az-.80f)-.075f,0))-.04f;float rim=fmaxf(r-.262f,az-.875f);
  float an=atan2f(p.y-.365f,p.x-WX[i]),sg=6.2831853f/10;an=an-sg*roundf(an/sg);float sp=fabsf(r*sinf(an))-.020f-.02f*(r/.26f);float hole=fmaxf(fmaxf(-sp,r-.235f),fmaxf(.062f-r,.80f-az));rim=fmaxf(rim,-hole);
  t=fmaxf(t,-(fmaxf(r-.255f,.82f-az)));if(t<d){d=t;M=1;}if(rim<d&&az>.7f){d=rim;M=r<.235f&&az<.82f?5:2;}}
 float e=bx(v(p.x,p.y,az),v(.86f,1.12f,.985f),v(.09f,.065f,.085f),.05f);if(e<d){d=e;M=0;}
 e=bx(p,v(-.25f,1.645f,0),v(.55f,.035f,.42f),.03f);if(e<d){d=e;M=4;}
 e=cy(p,v(-.22f,1.755f,0),.165f,.085f);if(e<d){d=e;M=4;}e=cy(p,v(-.22f,1.865f,0),.178f,.035f);{V q=sub(p,v(-.22f,1.88f,0));float f=(sqrtf(q.x*q.x/.031f+q.y*q.y/.0085f+q.z*q.z/.031f)-1)*.08f;e=fminf(e,f);}if(e<d){d=e;M=0;}
 e=cy(v(p.x,p.y,az),v(1.80f,.80f,.80f),.075f,.075f);if(e<d){d=e;M=4;}e=cy(v(p.x,p.y,az),v(-2.02f,.98f,.72f),.07f,.07f);if(e<d){d=e;M=4;}
 *m=M;return d;}
static float cartrace(V o,V d,R*r,float*alpha){float L=0,w=1;V base=v(0,DECK,36);o=sub(o,base);o.x*=DIRX;d.x*=DIRX;
 for(int b=0;b<4;b++){ // slab test against the car's box, then march
  float t0=0,t1=1e9f;const float lo[3]={-2.45f,0,-1.12f},hi[3]={2.45f,2.02f,1.12f};const float*O=&o.x,*D=&d.x;for(int a=0;a<3;a++){float i=1/D[a],p=(lo[a]-O[a])*i,q=(hi[a]-O[a])*i;if(p>q){float s=p;p=q;q=s;}t0=fmaxf(t0,p);t1=fminf(t1,q);}
  int m=0,got=0;float t=t0;if(t0<t1)for(int i=0;i<110&&t<t1;i++){float s=car(add(o,mul(d,t)),&m);if(s<.0009f){got=1;break;}t+=s*.8f;}
  if(!got){if(b==0)return 0;if(d.y<-.001f){V g=add(o,mul(d,-o.y/d.y));float sh=ss(.2f,1.6f,hypotf(fmaxf(fabsf(g.x)-2.0f,0),fmaxf(fabsf(g.z)-.7f,0)));L+=w*(.015f+.10f*sh);}else{V q=d;q.x*=DIRX;L+=w*sky(q);}break;}
  if(b==0)*alpha=1;V p=add(o,mul(d,t));int j;const float E=.0012f;float c=car(p,&j);V n=norm(v(car(add(p,v(E,0,0)),&j)-c,car(add(p,v(0,E,0)),&j)-c,car(add(p,v(0,0,E)),&j)-c));
  float alb=.80f,f0=.045f,ro=0;float az=fabsf(p.z);
  if(m==1){alb=.022f;f0=.02f;ro=.5f;}else if(m==2){alb=.42f;f0=.35f;ro=.15f;}else if(m==4){alb=.03f;f0=.05f;}else if(m==5){alb=.02f;f0=0;}
  if(m==0&&p.y<1.62f){
   float g=poly(GW,7,p.x,p.y);int side=fabsf(n.z)>.55f;
   if(side&&p.y>1.05f&&az<.92f){if(g<.0f){int pil=fabsf(p.x+.38f)<.028f||fabsf(p.x+1.23f+.35f*(p.y-1.13f))<.022f;alb=pil?.015f:.012f;f0=pil?.04f:.09f;}else if(g<.022f){alb=.02f;f0=.05f;}}
   else if(!side&&p.y>1.09f&&((p.x>.42f&&p.x<1.34f)||p.x<-1.5f)&&az<.72f){alb=.012f;f0=.09f;}
   else if(p.y>1.50f&&p.x>-1.35f&&p.x<.42f&&az<.62f){alb=.02f;f0=.07f;}
   float ar=fminf(hypotf(p.x-WX[0],p.y-.365f),hypotf(p.x-WX[1],p.y-.365f));if(ar<.462f&&az>.6f){alb=.025f;f0=.03f;ro=.4f;}
   if(p.y<.40f){alb=.025f;f0=.03f;ro=.4f;}else if(p.y<.425f)alb*=.45f;
   if(side&&p.y>.42f&&p.y<1.06f){float q=1;q=fminf(q,fabsf(p.x-(.80f-.10f*ss(.7f,.42f,p.y))));q=fminf(q,fabsf(p.x+.36f));if(p.y>.62f)q=fminf(q,fabsf(p.x+1.18f+.30f*(p.y-1.05f)));if(q<.0075f)alb=.03f;
    if(p.y>.905f&&p.y<.935f&&((p.x>-.28f&&p.x<-.06f)||(p.x>-1.12f&&p.x<-.90f)))alb=.32f;}
   if(p.x>1.92f&&p.y>.70f&&p.y<.80f&&az>.42f&&az<.86f){L+=w*(p.x>2.04f?5.5f:2.2f);break;}
   if(p.x<-2.06f&&p.y>.86f&&p.y<.94f&&az>.30f){L+=w*.75f;break;}
   if(p.x>2.1f&&p.y>.42f&&p.y<.64f&&az<.52f){alb=.02f;}
  }
  float co=fabsf(dot(d,n)),f=f0+(1-f0)*powf(1-co,5)*(m==0||m==4?1:.3f);o=add(p,mul(n,.004f));
  if(rnd(r)<f){d=refl(d,n);if(ro>0)d=norm(add(d,mul(cosdir(n,r),ro)));}else{w*=alb;d=cosdir(n,r);}
  if(w<.01f)break;}
 return L;}

static float o_z(V q,float T,V d){return CAMY*0+T*d.z-q.z;}
typedef float(*TR)(V,V,R*,float*);static TR TF;static int W,H,SPP,NEXT=0;static float X0,Y0,SC;static float*IMG,*AL;static pthread_mutex_t MU=PTHREAD_MUTEX_INITIALIZER;
static void*work(void*u){for(;;){pthread_mutex_lock(&MU);int y=NEXT++;pthread_mutex_unlock(&MU);if(y>=H)return 0;for(int x=0;x<W;x++){R r={(unsigned)(y*7919+x*104729+12345)|1u};for(int i=0;i<8;i++)rnd(&r);float s=0,a=0;
  for(int i=0;i<SPP;i++){float px=X0+(x+rnd(&r))/SC,py=Y0+(y+rnd(&r))/SC,al=0;V d=norm(v((px-560)/F,(HOR-py)/F,1));float c=TF(v(0,CAMY,0),d,&r,&al);s+=fminf(c,CAR?8:6);a+=al;}
  IMG[y*W+x]=s/SPP;AL[y*W+x]=a/SPP;}}}
int main(int n,char**a){CAR=!strcmp(a[1],"car");SPP=atoi(a[4]);if(CAR){DIRX=atof(a[3]);TF=cartrace;SC=6;X0=480;Y0=HOR+100;W=160*6;H=80*6;}else{scene();TF=city;SC=2;X0=Y0=0;W=CSSW*2;H=CSSH*2;
  FILE*f=fopen(a[3],"w");fprintf(f,"[");int c=0;for(int k=0;k<NS;k++){P*p=&S[k];if(!p->win||p->type)continue;int nu=ceilf(p->h.x/p->bay),nv=p->h.y/p->fl;for(int i=-nu;i<nu;i++)for(int j=2;j<nv;j++){if(j%14==13&&p->mat!=PUNCH)continue;
   float u0=p->mat==PUNCH?.2f:.07f,u1=p->mat==PUNCH?.8f:.93f,v0=p->mat==CURTAIN?.24f:p->mat==PUNCH?.24f:.38f,v1=p->mat==PUNCH?.82f:.94f;int ok=1;V q0,q1;
   for(int s=0;s<4&&ok;s++){V q=v(p->c.x+(i+(s&1?u1:u0))*p->bay,p->c.y+(j+(s&2?v1:v0))*p->fl,p->lo.z),d=norm(sub(q,v(0,CAMY,0)));if(s==0)q0=q;if(s==3)q1=q;float T=1e9f;V N;ok=hit(v(0,CAMY,0),d,&T,&N)==k&&N.z<-.98f&&fabsf(o_z(q,T,d))<.6f;}
   if(ok)fprintf(f,"%s[%.1f,%.1f,%.1f,%.1f]",c++?",":"",560+q0.x/q0.z*F,HOR-(q1.y-CAMY)/q1.z*F,(q1.x-q0.x)/q0.z*F,(q1.y-q0.y)/q0.z*F);}}
  fprintf(f,"]");fclose(f);fprintf(stderr,"%d prims, %d windows\n",NS,c);if(SPP<1)return 0;}
 IMG=calloc(W*H,4);AL=calloc(W*H,4);pthread_t t[8];for(int i=0;i<8;i++)pthread_create(&t[i],0,work,0);for(int i=0;i<8;i++)pthread_join(t[i],0);
 FILE*f=fopen(a[2],"wb");int hd[2]={W,H};fwrite(hd,4,2,f);fwrite(IMG,4,W*H,f);fwrite(AL,4,W*H,f);fclose(f);return 0;}
