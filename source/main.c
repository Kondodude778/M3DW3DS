#include <3ds.h>
#include <citro3d.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>
#include "assets.h"
#include "fx5.h"
#include "walk.h"
#include "view_shbin.h"
u32 __ctru_linear_heap_size=46*1024*1024;
static FILE *pack;
static bool asset(void *dest,long pos,size_t size){
 if(!dest||fseek(pack,pos,SEEK_SET))return false;
 while(size){size_t n=size>131072?131072:size;
  if(fread(dest,1,n,pack)!=n)return false;
  dest=(unsigned char*)dest+n;size-=n;
 }
 return true;
}
typedef struct {float x,y,z;u8 color[4];float u,v;} V;
typedef struct {int first,num;float x,y,z,X,Y,Z;int level,tex;} Batch;
typedef struct {int type,level;float x,y,z;} Obj;
typedef struct {float x,y,z;} Point;
#define NB (LEN_batches/sizeof(Batch))
#define NO (LEN_objects/sizeof(Obj))
static Batch batch[NB];static Obj initial[NO];static int ranges[STATIC_START][2];
static Obj obj[NO];static bool dead[NO];
static V *verts;
_Static_assert(sizeof(V)==24,"PICA vertex stride");
static int level,slot,coins,stars,cleared[3],screen,selected;
static float x,y,z,speedY,yaw,clockGame,invincible,attack,age,walk,air,remain;
static float surface,splash;static bool swimming;
static bool grounded,cat,checkpoint,sound;
static Point home,pipeTo;static float pipeIn;
static int trunk=-1;static bool megaTaken;
static float mega,releaseTree,bounce[NO],pipeExit,pipeTilt,pipeAge;
static float growth(void){return 1+1.8f*fmaxf(0,fminf(1,fminf(mega,10-mega)*3));}
static float treetop(int t){return t==20?1330:t==21?630:0;}
static const Point tube[][12]={
 {{6028,3410,619},{6311,3410,336},{6735,3410,-88},{6947,3410,-301},{7301,3410,-513},{7513,3410,-866},{7725,3410,-1078},{7937,3410,-1290},{8079,3410,-1432},{8079,3110,-1432},{8475,700,-1750}},
 {{6300,407,1561},{6450,407,1561},{6750,407,1561},{6950,407,1561},{6950,407,1261},{6950,407,861},{6950,407,461},{6950,407,90}},
 {{6962,359,-10650},{6962,359,-10800},{6962,359,-11400},{6962,359,-12000},{6962,359,-12300},{7262,359,-12300},{7562,359,-12300},{7962,359,-12300},{8190,359,-12300}},
 {{18500,950,-4960},{18500,950,-5300},{18500,1550,-5300},{18500,1550,-6100},{18500,1900,-6100},{18500,1890,-6380}},
 {{-1160,2100,2700},{-900,2100,2700},{-900,2600,2700},{-580,2600,2700}},
 {{1450,2600,2700},{1450,3000,2700},{2750,3000,2700},{3010,3000,2700}}
};
static int ride=-1,segment;static float rideTime;
static int nearby(void){
 float best=415*415;int match=-1;
 for(int i=0;i<6;i++){
  Point p=tube[i][0];
  float d=(x-p.x)*(x-p.x)+(z-p.z)*(z-p.z);
  if(level==((i==1||i==2)?2:1)&&fabsf(y-p.y)<490&&d<best){best=d;match=i;}
 }
 return match;
}

static float azimuth,pitch=.58f,runSpeed,vx,vz,cy,sy;
static bool climbing,hasC,pound,crouching,longJump;
static float roll,dash,intro,finish,poleY;
static int score,lives=5,choice,hero,pick;
static float menuAge,hover,enter,pan;
static Point launch;
static float manualH,manualV,camDist=1600,camFov=35,camOffset=200;
static int latchH,latchV;
static bool resetView;

static ndspWaveBuf wave,loopWave;
static void *pcm;
static int current=-1;
static u8 *effects;
static ndspWaveBuf effectWave[2];
static void effect(int index){
 if(!sound||!effects)return;
 int c=index==8||index==27||index==26?2:1;
 ndspChnWaveBufClear(c);ndspChnReset(c);ndspChnSetRate(c,fx[index][1]);
 ndspChnSetFormat(c,NDSP_FORMAT_MONO_PCM16);
 ndspWaveBuf *w=effectWave+c-1;memset(w,0,sizeof(*w));
 w->data_vaddr=effects+fx[index][0];w->nsamples=fx[index][2];
 ndspChnWaveBufAdd(c,w);
}
#include "audio.h"
static void music(int i){
 if(!sound||i==current)return;
 const int offsets[]={OFF_Map01,OFF_Field01,OFF_Chika,OFF_Goal01,OFF_Demo01A},sizes[]={LEN_Map01,LEN_Field01,LEN_Chika,LEN_Goal01,LEN_Demo01A,1144762};
 ndspChnWaveBufClear(0);ndspChnReset(0);
 current=-1;unsigned bytes=i>=6?bgmTable[i-6][1]:sizes[i];
 if(i>=6){
  FILE *f=fopen("romfs:/audio.bin","rb");if(!f)return;
  bool ok=!fseek(f,bgmTable[i-6][0],SEEK_SET)&&fread(pcm,1,bytes,f)==bytes;fclose(f);if(!ok)return;
 }else if(i==5){FILE *t=fopen("romfs:/title.pcm","rb");if(!t)return;
  size_t got=fread(pcm,1,1144762,t);fclose(t);if(got!=1144762)return;
 }else if(!asset(pcm,offsets[i],sizes[i]))return;
 DSP_FlushDataCache(pcm,bytes);
 float mix[12]={.54f,.54f};ndspChnSetMix(0,mix);ndspChnSetRate(0,i>=6?16000:22050);ndspChnSetFormat(0,NDSP_FORMAT_MONO_PCM16);
 memset(&wave,0,sizeof wave);wave.data_vaddr=pcm;wave.nsamples=bytes/2;wave.looping=i==7;const int starts[]={0x23000,0x2a000,0x15000,0,0,0x16864};
 unsigned lead=i>=6?bgmTable[i-6][2]:(starts[i]*441ULL+320)/640;
 if(lead&&lead<wave.nsamples){
  memset(&loopWave,0,sizeof loopWave);loopWave.data_vaddr=(short*)pcm+lead;
  loopWave.nsamples=wave.nsamples-lead;loopWave.looping=true;wave.nsamples=lead;
 }else lead=0;
 ndspChnWaveBufAdd(0,&wave);if(lead)ndspChnWaveBufAdd(0,&loopWave);current=i;
}
#ifndef HOST_TEST
static C3D_Tex textures[LEN_textures/32768+72];
#endif
#include "courses.h"
static int fileMode,sourceSlot,fileHero[3],fileLives[3]={5,5,5},fileLoss[3],fileCoins[3];
static bool previewParty;
static float fileDrop;

static float lostTime,hurtTime,returnFade,stompTime;
static Point stompAt,pipeFrom;
static int stompID=-1;
static float grip;static int bestStars[3][11];
static float lift6;
static void warp(Point p){lift6=0;grip=0;swimming=false;splash=0;trunk=-1;mega=pipeIn=pipeExit=pipeAge=0;resetView=true;dash=0;ride=-1;vx=vz=runSpeed=roll=0;climbing=pound=crouching=longJump=false;x=p.x;y=p.y;z=p.z;speedY=0;invincible=1.5f;grounded=false;air=0;}
// Seek the nearest broad triangle for catalog entries without a usable start.
static Point testLanding(Point src){
 Point best=src;float cost=1e20f;
 for(int j=STATIC_START;j<NB;j++){
  Batch b=batch[j];if(b.level!=level)continue;
  for(int k=b.first;k<b.first+b.num;k+=3){
   V *a=verts+k,*d=a+1,*e=a+2;
   float area=fabsf((d->x-a->x)*(e->z-a->z)-(e->x-a->x)*(d->z-a->z));
   if(area<1800||fabsf(a->y-d->y)+fabsf(a->y-e->y)>180)continue;
   Point m={(a->x+d->x+e->x)/3,(a->y+d->y+e->y)/3+6,(a->z+d->z+e->z)/3};
   float dx=m.x-src.x,dy=m.y-src.y,dz=m.z-src.z;
   float c=dx*dx+dy*dy+dz*dz+2e8f/area;
   if(c<cost){cost=c;best=m;}
  }
 }
 return best;
}
static void resetRiver(void);
static void load(int l){resetRiver();
 stompID=-1;stompTime=hurtTime=0;megaTaken=false;memset(bounce,0,sizeof bounce);enter=0;pan=0;
 if(!courseData(l)){l=0;if(!courseData(0))return;}
 score=0;manualH=manualV=intro=0;yaw=l==1?3.14159f:1.5708f;azimuth=0;pitch=l?.262f:.61f;level=l;checkpoint=false;remain=500;coins=stars=0;age=0;attack=0;
 memcpy(obj,initial,LEN_objects);memset(dead,0,sizeof dead);
 #ifdef COURSE_TEST
 if(l>10&&catalog[cursor].seconds>0)remain=catalog[cursor].seconds;
 flying=false;home=l>10?catalog[cursor].start:spawn[l];
 if(l==6||l==24||l==25||l==26||l==41||l==45||l==51||l==52||l==57||l==62||l==64||l==69||l==73||l==82||l==84||l==86||l==100||l==103||l==118||l==120||l==125||l==132||l==134||l==141||l==146||l==147||l==153||l==155||l==158||l==159||l==162||l==166)home=testLanding(home);
#else
 home=spawn[l];if(l==6)home=testLanding(home);
#endif
 if(!l){home=nodes[selected];home.z+=220;home.y+=55;}
 warp(home);
 const int theme[]={0,1,2,5,1,6,7,8,9,1,0};
 if(l!=3)music(l==2&&x>=30000?1:theme[l>10?1:l]);

}
static float distance2(float a,float b){return (x-a)*(x-a)+(z-b)*(z-b);}
static bool block(int t){return t==7||t==8||t==15||t==16||t==32;}
#include "contact.h"
static float floorAt(float px,float pz,float top){
 float best=(level==1||level==2)?terrainAt(px,pz,top,false):-1e6f;
 if(level!=1&&level!=2)
 for(int j=STATIC_START;j<NB;j++){
  const Batch *b=batch+j;
  if(!b->num||b->level!=level||px<b->x||px>b->X||pz<b->z||pz>b->Z||b->y>top||b->Y<=best)continue;
  for(int i=b->first;i<b->first+b->num;i+=3){
   V *a=verts+i,*d=a+1,*e=a+2;
   float ax=d->x-a->x,az=d->z-a->z,bx=e->x-a->x,bz=e->z-a->z,det=ax*bz-az*bx;
   if(fabsf(det)<1)continue;
   float m=(px-a->x)*bz-(pz-a->z)*bx,n=(pz-a->z)*ax-(px-a->x)*az;
   if(det<0){det=-det;m=-m;n=-n;}
   if(m<0||n<0||m+n>det)continue;
   float h=a->y+((d->y-a->y)*m+(e->y-a->y)*n)/det;
   if(h<=top&&h>best)best=h;
  }
 }
 for(int j=0;j<NO;j++){
  Obj o=obj[j];if(dead[j]||o.level!=level||!block(o.type))continue;
  if(fabsf(px-o.x)<66&&fabsf(pz-o.z)<66&&o.y+100<=top&&o.y+100>best)best=o.y+100;
 }
 if(level)for(int i=0;i<NO;i++)if(obj[i].level==level&&treetop(obj[i].type)){
  float ax=px-obj[i].x,az=pz-obj[i].z,ty=obj[i].y+treetop(obj[i].type);
  if(ax*ax+az*az<145*145&&ty<=top&&ty>best)best=ty;
 }
 return best;
}
static void save(void){
 FILE *f=fopen(SAVEFILE,"wb");
 if(f){setvbuf(f,NULL,_IONBF,0);fwrite(cleared,sizeof cleared,1,f);
#if !defined(COURSE_TEST)||defined(CAMPAIGN)
  fwrite(bestStars,sizeof bestStars,1,f);fwrite(fileHero,sizeof fileHero,1,f);fwrite(fileLives,sizeof fileLives,1,f);fwrite(fileLoss,sizeof fileLoss,1,f);fwrite(fileCoins,sizeof fileCoins,1,f);
#endif
#if defined(COURSE_TEST)&&!defined(CAMPAIGN)
  fwrite("R3QA",4,1,f);
  for(unsigned i=0;i<COURSE_COUNT;i++){
   Course a=catalog[i];
   u8 state[]={a.world,a.stage,1,a.green,a.stamp,31};
   fwrite(state,1,sizeof state,f);
  }
#endif
  fclose(f);}
}
static void enterPipe(Point target){
 pipeTo=target;pipeIn=.25f;vx=vz=speedY=runSpeed=0;pound=false;effect(18);
}
#include "pond.h"
static float waterHeight(float px,float pz){
 if(level!=1)return -100000;
 for(int i=0;i<sizeof pond/sizeof *pond;i++){
  const float *q=pond[i];float ax=q[2]-q[0],az=q[3]-q[1],bx=q[4]-q[0],bz=q[5]-q[1];
  float dx=px-q[0],dz=pz-q[1],d=ax*bz-az*bx;if(fabsf(d)<.1f)continue;
  float u=(dx*bz-dz*bx)/d,v=(dz*ax-dx*az)/d;
  if(u>=0&&v>=0&&u+v<=1)return q[6];
 }
 return -100000;
}
// CourseSelectW1Zone nodes, with access spurs to miniatures.
typedef struct{float x,z,h,X,Z,H;} Walkway;
#include "motion6.h"
static float mapHeight(float a,float b){
 float best=205*205,h=-1e6f;
 for(unsigned i=0;i<sizeof paths/sizeof *paths;i++){
  Walkway r=paths[i];float dx=r.X-r.x,dz=r.Z-r.z;
  float u=fminf(1,fmaxf(0,((a-r.x)*dx+(b-r.z)*dz)/(dx*dx+dz*dz)));
  float ex=a-r.x-u*dx,ez=b-r.z-u*dz,d=ex*ex+ez*ez;
  if(d<best){best=d;h=r.h+(r.H-r.h)*u+14;}
 }
 if(h>-40)return h;
 // Wall links and castle approaches are collision surfaces only.
 if(fabsf(b-nodes[8].z)<190&&a>=nodes[2].x&&a<=nodes[4].x)return 14;
 if(fabsf(a-nodes[7].x)<190&&b<150&&b>=nodes[7].z)return 14+200*(150-b)/(150-nodes[7].z);
 return floorAt(a,b,340);
}
static void loseLife(void){
 fileLoss[slot]++;
 cat=false;mega=0;trunk=ride=-1;vx=vz=speedY=0;climbing=swimming=false;
 if(--lives<=0){lives=0;lostTime=0;screen=7;}
 else{resetRiver();warp(home);if(remain<=0)remain=500;}
}
#include "riverstep.h"
static void step(float dt,u32 held,u32 down,circlePosition pad){
 splash=fmaxf(0,splash-dt);stompTime=fmaxf(0,stompTime-dt);hurtTime=fmaxf(0,hurtTime-dt);
 if(pipeIn>0){
  pipeIn-=dt;y-=dt*330;
  if(pipeIn<=0){warp(pipeTo);if(level==2)music(x<30000?2:1);pipeExit=.2f;effect(18);}
  return;
 }
 mega=fmaxf(0,mega-dt);pipeExit-=dt;releaseTree-=dt;
 if(level==1&&!megaTaken&&distance2(10950,-6100)<175*175&&fabsf(y-2200)<220){megaTaken=true;mega=10;effect(4);}
 clockGame+=dt;age+=dt;invincible-=dt;attack-=dt;
 if(!level){
  if(enter>0){
   enter+=dt;float f=fminf(1,enter/.64f);Point dest=nodes[selected];
   x=launch.x+(dest.x-launch.x)*f;z=launch.z+(dest.z-launch.z)*f;
   y=launch.y+4*f*(1-f)*420+(dest.y+100-launch.y)*f;
   grounded=false;speedY=1;runSpeed=0;
   if(f>=1){enter=0;
#ifdef COURSE_TEST
    if(selected==11){cursor=9;load(catalog[cursor].id);}else
#endif
    load(selected);
    intro=2.6f;}
   return;
  }
  float best=1e20f;
  int maxNode=10;
#ifdef COURSE_TEST
  maxNode=11;
#endif
  for(int i=1;i<=maxNode;i++)if(i!=3){
   float d=distance2(nodes[i].x,nodes[i].z);
   if(d<best){best=d;selected=i;}
  }
  if((down&KEY_A)&&best<395*395){launch=(Point){x,y,z};enter=.001f;yaw=atan2f(nodes[selected].x-x,nodes[selected].z-z);effect(17);return;}
 }else{
  remain-=dt;
  if(remain<=0){loseLife();return;}
  if(riverStep(dt,down,pad))return;
  roll-=dt;
  if(grounded){pound=false;longJump=false;}
  crouching=grounded&&(held&KEY_R);
  if(!grounded&&(down&KEY_R)&&air>.08f){pound=true;attack=0;roll=0;longJump=false;}
  if(crouching&&(down&KEY_X))roll=.36f;
  int gate=ride<0&&pipeExit<=0?nearby():-1;
  if(gate>=0){
   Point p=tube[gate][0];float a=p.x-x,b=p.z-z;
   float approach=(pad.dx*(a*cosf(azimuth)+b*sinf(azimuth))+pad.dy*(a*sinf(azimuth)-b*cosf(azimuth)));
   if(((down|held)&(KEY_DOWN|KEY_R))||(a*a+b*b<150*150&&fabsf(y-p.y)<195&&approach>3200)){
    ride=gate;pipeFrom=(Point){x,y,z};effect(20);pipeAge=0;pipeTilt=0;pound=false;segment=0;rideTime=0;}}
  if(ride>=0){
   static const int count[]={11,8,9,6,4,4};
   pipeAge+=dt;if(pipeAge<.16f){
    float f=pipeAge/.16f;Point p=tube[ride][0];
    x=pipeFrom.x+(p.x-pipeFrom.x)*f;y=pipeFrom.y+(p.y-70-pipeFrom.y)*f;z=pipeFrom.z+(p.z-pipeFrom.z)*f;return;
   }
   Point a=tube[ride][segment],b=tube[ride][segment+1];
   float d=hypotf(hypotf(b.x-a.x,b.y-a.y),b.z-a.z);
   rideTime=fminf(1,rideTime+dt*2300/d);
   x=a.x+(b.x-a.x)*rideTime;y=a.y+(b.y-a.y)*rideTime-70;z=a.z+(b.z-a.z)*rideTime;
   pipeTilt=atan2f(hypotf(b.x-a.x,b.z-a.z),b.y-a.y);if(b.x!=a.x||b.z!=a.z)yaw=atan2f(b.x-a.x,b.z-a.z);grounded=false;
   if(rideTime>=1){rideTime=0;if(++segment>=count[ride]-1){warp(b);pipeExit=.2f;effect(21);}}
   return;
  }
  if((down&KEY_X)&&!crouching&&!pound){attack=.32f;if(cat)effect(grounded?5:6);}
  if(level==1&&(down&(KEY_DOWN|KEY_R))){
   if(distance2(10000,-4900)<300*300)enterPipe((Point){-18650,6060,-3700});
   else if(distance2(-17130,-3700)<300*300)enterPipe((Point){10650,800,-4350});
  }
  if(level==2&&distance2(37500,-350)<260*260&&(down&(KEY_DOWN|KEY_R)))enterPipe((Point){-1300,190,1250});
  if(level==2&&distance2(13750,-12500)<300*300&&(down&(KEY_DOWN|KEY_R)))enterPipe((Point){47900,120,-300});
 }
 float dx=pad.dx/145.f,dz=-pad.dy/145.f,mag=sqrtf(dx*dx+dz*dz);
 if(mag<.15f)dx=dz=0;else{yaw=atan2f(dx,dz);walk+=dt*14;if(mag>1){dx/=mag;dz/=mag;}}
 const Motion6 m6=motion6[hero];
 bool running=(held&(KEY_Y|KEY_X))&&mag>.6f&&!crouching;
 if(!running||vx*sinf(yaw-azimuth)+vz*cosf(yaw-azimuth)<0)dash=0;else if(grounded)dash=fminf(.601f,dash+dt*36/m6.SuperDashTimer);
 float speed=60*(running?(dash>=.6f?m6.SuperDashSpeed:m6.DashMaxSpeed):m6.NormalMaxSpeed)*(cat?1.15f:1);
 if(crouching)speed=195;
 if(roll>0||longJump||(cat&&attack>0&&mag<.15f)){
  speed=60*(longJump?m6.LongJumpFastSpeed:m6.RollingAttackVelH);dx=sinf(yaw+azimuth);dz=cosf(yaw+azimuth);
 }
 if(pound){speedY=-2050;speed=0;vx=vz=0;}
 if(cat&&attack>0&&!grounded){speed=1300;speedY=-450;}
 float mx=cosf(azimuth)*dx-sinf(azimuth)*dz,mz=sinf(azimuth)*dx+cosf(azimuth)*dz;
 if(level&&trunk<0&&releaseTree<=0&&!mega&&mag>.28f){
  for(int i=0;i<NO;i++){
   Obj q=obj[i];if(q.level!=level||!treetop(q.type)||y<q.y-60||y>q.y+treetop(q.type)-25)continue;
   if(distance2(q.x,q.z)<144*144&&(q.x-x)*mx+(q.z-z)*mz>12){trunk=i;break;}
  }
 }
 if(trunk>=0){
  Obj q=obj[trunk];float top=q.y+treetop(q.type);
  if(down&(KEY_B|KEY_A)){trunk=-1;releaseTree=.35f;speedY=1490;grounded=false;climbing=false;air=.1f;effect(0);}
  else{
   yaw=atan2f(q.x-x,q.z-z);climbing=true;air=0;grounded=false;vx=vz=speedY=0;runSpeed=310;
   x=q.x-sinf(yaw)*99;z=q.z-cosf(yaw)*99;y+=dt*620*mag;
   if(y>=top){y=top;trunk=-1;releaseTree=.25f;grounded=true;climbing=false;}
   return;
  }
 }
 if(mag>.15f)yaw=atan2f(mx,mz);
 float change=(grounded?(mag<.15f?3600*(runSpeed>m6.NormalMaxSpeed*60?m6.DashMaxSpeed/m6.DashBrakeFrame:m6.NormalMaxSpeed/m6.BrakeFrame):4100):2300)*dt;
 vx+=fminf(change,fmaxf(-change,mx*speed-vx));
 vz+=fminf(change,fmaxf(-change,mz*speed-vz));runSpeed=sqrtf(vx*vx+vz*vz);
 float nx=x+vx*dt,nz=z+vz*dt;
 if(!level){
  float ground=mapHeight(nx,nz);
  if(ground< -40||ground>y+95){
   float side=mapHeight(nx,z);
   if(side>=-40&&side<=y+95){nz=z;vz=0;ground=side;}
   else{nx=x;vx=0;ground=mapHeight(x,nz);if(ground< -40||ground>y+95){nz=z;vz=0;ground=y;}}
  }
  x=nx;z=nz;y=ground;grounded=true;speedY=air=0;return;
 }
 bool touch=level&&walls(&nx,&nz);
 float h=floorAt(nx,nz,y+(grounded?45:speedY<=0?40:4));
 if(level&&speedY<=0&&h<y-48&&fabsf(nx-x)+fabsf(nz-z)>2){
  float mid=floorAt((x+nx)*.5f,(z+nz)*.5f,y+32);
  if(mid>h+55&&mid>=y+speedY*dt-12&&mid<=y+32){
   nx=(nx+x)*.5f;nz=(nz+z)*.5f;h=mid;
  }
 }
 climbing=false;
 if(grounded)grip=0;
 if(cat&&!pound&&!swimming&&(held&(KEY_A|KEY_B))&&mag>.15f&&air<1.3f&&grip<m6.WallClimbFrame1/60){
  float wall=floorAt(nx+mx*56,nz+mz*56,y+790);
  float ax=nx+mx*9,az=nz+mz*9;
  if(touch||wall>y+60||(!grounded&&walls(&ax,&az))){
   climbing=true;speedY=m6.WallClimbDashMaxSpeed*60;grip+=dt;
  }
 }
 x=nx;z=nz;
 if(grounded)air=0;else air+=dt;
 if(level&&(down&(KEY_A|KEY_B))&&air<.09f&&!pound){
  longJump=crouching&&(runSpeed>140||mag>.5f);roll=0;
  if(longJump){vx=60*m6.LongJumpFastSpeed*sinf(yaw);vz=60*m6.LongJumpFastSpeed*cosf(yaw);}
  hover=0;lift6=longJump?0:m6.JumpPowCountMax/60;
  speedY=longJump?1120:60*((held&(KEY_A|KEY_B))?m6.JumpPow:m6.JumpPowLow);effect(runSpeed>710?1:0);grounded=false;air=.2f;}
 if(hero==2&&!cat&&!pound&&speedY<0&&(held&(KEY_A|KEY_B))&&hover<1.2f){hover+=dt;speedY=-70;}
 surface=waterHeight(x,z);
 bool wet=surface>-5000&&y<surface-45&&y>surface-900&&ride<0;
 if(wet&&!swimming){effect(23);splash=.42f;speedY*=.25f;}
 swimming=wet;
 float old=y;
 if(swimming){
  air=0;pound=false;vx*=1-2*dt;vz*=1-2*dt;
  speedY+=((surface-y-75)*12-speedY*4)*dt;
  if(down&(KEY_B|KEY_A)){speedY=y>surface-105?60*m6.SwimJumpPow:510;effect(22);}
  speedY=fmaxf(speedY,-340);
 }else{
  if(speedY<=0||!(held&(KEY_A|KEY_B))||climbing||pound)lift6=0;
  float lift=fminf(dt,lift6);lift6-=lift;
  if(!climbing)speedY-=3600*m6.Gravity*(dt-lift);
 }
 y+=speedY*dt;
 if(level&&speedY>0){float ceiling=terrainAt(x,z,old+140,true);if(y+145>=ceiling){y=ceiling-145;speedY=0;}}
 grounded=speedY<=0&&y<=h+(grounded?41:0)&&h<=old+46;
 if(grounded){speedY=0;y=h;}
 if(level&&(y<(level>10?home.y-8000:level==5?-40000:-3700)||air>2.8f)){loseLife();return;}
 for(int j=0;j<NO;j++){
  Obj *o=obj+j;int t=o->type;if(dead[j]||o->level!=level)continue;
  if(t==5||t==6){const Obj *original=(const Obj*)(initial);float next=original[j].x+120*sinf(clockGame*1.7f+j);
   if(level&&distance2(o->x,o->z)<1800*1800){float ground=terrainAt(next,o->z,o->y+65,false);if(fabsf(ground-o->y)<160){o->x=next;o->y=ground;}}
   else o->x=next;}
  float d=distance2(o->x,o->z);
  if(d>220*220)continue;
  if(mega>0&&o->y>y-120&&o->y<y+410&&(t==5||t==6||t==8||t==15)){dead[j]=true;score+=200;continue;}
  if(block(t)&&d<83*83&&speedY>0&&old+145<=o->y&&y+145>=o->y){
   y=o->y-145;speedY=-60;if(t==7){bounce[j]=clockGame;o->type=32;effect(8);}else if(t==8||t==15)dead[j]=true;
  }
  if(pound&&block(t)&&d<90*90&&fabsf(y-o->y-100)<55){
   if(t==7){bounce[j]=clockGame;o->type=32;effect(8);}else if(t==8||t==15)dead[j]=true;
  }
  if(t==32&&bounce[j]>0&&clockGame-bounce[j]>.24f&&d<185*185&&fabsf(o->y-y)<480){cat=true;effect(4);bounce[j]=-1;}
  if(t!=11&&fabsf(o->y-y)>180)continue;
  if(t==11&&d<138*138&&y>=o->y-110&&y<=o->y+980){finish=0;poleY=o->y;x=o->x+42;z=o->z;vx=vz=runSpeed=0;manualH=manualV=0;music(3);if(level<=10){cleared[slot]|=1<<(level-1);if(stars>bestStars[slot][level])bestStars[slot][level]=stars;}fileHero[slot]=hero;fileLives[slot]=lives;fileCoins[slot]=(fileCoins[slot]+coins)%100;save();screen=3;return;}
  if(t==10&&d<135*135){home=(Point){o->x,o->y+20,o->z};checkpoint=true;}
  if((t==5||t==6)&&(((cat||hero==4)&&attack>0)||roll>0||pound)){score+=200;dead[j]=true;continue;}
  if(d>105*105||((t==5||t==6)&&y>o->y+(t==5?125:165)))continue;
  if(t==2||t==3||t==4){dead[j]=true;score+=t==2?100:t==3?4000:1000;coins+=t==2;stars+=t==3;if(t==4){effect(4);cat=true;}else effect(8);}
  if(t==5||t==6){
   if(speedY<0&&old>o->y+55){dead[j]=true;score+=200;speedY=60*((held&(KEY_A|KEY_B))?m6.TrampleHighJump:m6.TrampleJump);stompID=j;stompAt=(Point){o->x,o->y+70,o->z};stompTime=.35f;effect(8);}
   else if(invincible<=0){effect(7);if(cat||mega>0){cat=false;mega=0;invincible=2;hurtTime=.45f;speedY=520;grounded=false;}else {loseLife();return;}}
  }
 }
}
#define NT (LEN_textures/32768)

static C3D_RenderTarget *target;
static C3D_Mtx view;
static int driftLoc;static int flowLoc;static int uniformLoc,hazeLoc,bound,drawn,faces;
static void atmosphere(bool on){
 C3D_TexEnv *env=C3D_GetTexEnv(1);C3D_TexEnvInit(env);
 if(on){
  C3D_TexEnvSrc(env,C3D_RGB,GPU_CONSTANT,GPU_PREVIOUS,GPU_PRIMARY_COLOR);
  C3D_TexEnvOpRgb(env,GPU_TEVOP_RGB_SRC_COLOR,GPU_TEVOP_RGB_SRC_COLOR,GPU_TEVOP_RGB_SRC_ALPHA);
  C3D_TexEnvFunc(env,C3D_RGB,GPU_INTERPOLATE);
  C3D_TexEnvColor(env,level==2&&x<30000?0xff484025:level==3?0xff271416:level==0?0xffffffff:0xffffa375);
  C3D_TexEnvSrc(env,C3D_Alpha,GPU_CONSTANT,GPU_PREVIOUS,GPU_PRIMARY_COLOR);
 }
 C3D_FVUnifSet(GPU_VERTEX_SHADER,hazeLoc,on?.000082f:0,on?-.17f:0,on?0:1,.60f);
}
static float camY,centerX,centerZ,width,tilt,sn,cs;
static void matrix(C3D_Mtx *m){C3D_FVUnifMtx4x4(GPU_VERTEX_SHADER,uniformLoc,m);}
static void draw(const Batch *b){
 if(bound!=b->tex){bound=b->tex;C3D_TexBind(0,&textures[bound]);}
 C3D_DrawArrays(GPU_TRIANGLES,b->first,b->num);drawn++;faces+=b->num/3;
}
#include "visibility.h"
#include "camera.h"
static float clampf(float v,float lo,float hi){return fminf(hi,fmaxf(lo,v));}
static void follow(float dt,circlePosition stick){
 if(level==3){
  float t=fminf(1,age/3);t=t*t*(3-2*t);
  azimuth=-.78539816f;pitch=(10-15*t)*.017453293f;camDist=2200+100*t;camFov=35;
  centerX=2150;camY=500;centerZ=2500;resetView=false;return;
 }
 const Zone *q=NULL;float volume=1e30f;
 for(int i=0;i<sizeof zones/sizeof zones[0];i++){
  const Zone *a=zones+i;
  if(a->level!=level||fabsf(x-a->x)>a->w||fabsf(z-a->z)>a->d||y<a->y-50||y>a->y+2*a->h+50)continue;
  float size=a->w*a->h*a->d;if(size<volume){q=a;volume=size;}
 }
 float base=q?q->pitch:level==3?9:level?30:35;
 if(abs(stick.dx)<26)latchH=0;
 if(abs(stick.dy)<26)latchV=0;
 if(!latchH&&abs(stick.dx)>48){manualH+=copysignf(q?q->hs:45,stick.dx);latchH=1;}
 if(!latchV&&abs(stick.dy)>48){manualV+=copysignf(q?q->vs:15,stick.dy);latchV=1;}
 manualH=clampf(manualH,q?q->hmin:-45,q?q->hmax:45);
 if(level>10)base=35;
 float target=clampf(base+manualV,q?q->vmin:8,q?q->vmax:50);
 if(latchV)manualV=target-base;
 float f=resetView?1:fminf(1,dt*(q?360/fmaxf(q->frames,30):7));
 azimuth+=(((q?q->yaw:0)+manualH)*.017453293f-azimuth)*f;
 pitch+=(target*.017453293f-pitch)*f;
 camDist+=((q?q->dist:level==3?2000:level>10?870:level?1800:2100)+(growth()-1)*450-camDist)*f;
 camFov+=((q?q->fov:35)-camFov)*f;
 camOffset+=((q?q->offset:0)-camOffset)*f;
 float lead=level&&level<3?clampf(vx*.18f,-240,240):0;
 float gx=level==3?1190:x+lead,gz=level==3?2120:z+clampf(vz*.17f,-220,220);
 float gy=level==3?300:level?y+166+camOffset:100;
 if(resetView||fabsf(gx-centerX)>1600||fabsf(gz-centerZ)>1600){centerX=gx;centerZ=gz;camY=gy;}
 centerX+=(gx-centerX)*fminf(1,dt*11);centerZ+=(gz-centerZ)*fminf(1,dt*11);
 camY+=(gy-camY)*fminf(1,dt*(grounded?9:4));
 if(level==5&&riverState==1){camDist=2200;camY=y+110;pitch=.48f;azimuth=0;centerX=x;centerZ=z-400;}
 if(pan>0){
  float a=pan*pan*(3-2*pan);
  camDist+=(3000-camDist)*a;centerX+=400*a;camY+=400*a;
 }
 resetView=false;
}
#include "overlay.h"
#include "detail.h"
static V *details;
static bool readDetails(void){
 FILE *f=fopen("romfs:/detail.bin","rb");if(!f)return false;
 details=linearAlloc(DETAIL_BYTES);if(!details||fread(details,1,DETAIL_BYTES,f)!=DETAIL_BYTES){fclose(f);return false;}
 GSPGPU_FlushDataCache(details,DETAIL_BYTES);
 for(int i=0;i<DETAIL_TEX;i++){
  C3D_Tex *t=textures+NT+48+i;
  if(!C3D_TexInit(t,128,128,GPU_RGB565)||fread(t->data,1,32768,f)!=32768){fclose(f);return false;}
  C3D_TexSetWrap(t,GPU_REPEAT,GPU_REPEAT);C3D_TexSetFilter(t,GPU_LINEAR,GPU_LINEAR);C3D_TexFlush(t);
 }
 fclose(f);
 return true;
}
static bool readRoutes(void){
 if(routeData)return true;
 FILE *f=fopen("romfs:/route.bin","rb");if(!f)return false;
 setvbuf(f,NULL,_IONBF,0);
 size_t bytes=6399648+29628*(sizeof(V)+144);routeData=malloc(bytes);
 size_t got=0;
 while(routeData&&got<bytes){
  size_t n=bytes-got;if(n>131072)n=131072;
  if(fread((char*)routeData+got,1,n,f)!=n)break;
  got+=n;
 }
 fclose(f);if(got!=bytes){free(routeData);routeData=NULL;return false;}return true;
}
static V *coast;static C3D_Tex cloud;
static bool readSea(void){
 size_t bytes=(SEA_FIRST+SEA_COUNT)*sizeof(V);
 coast=linearAlloc(bytes);if(!coast||!C3D_TexInit(&cloud,256,256,GPU_L8))return false;
 FILE *f=fopen("romfs:/tide.bin","rb");if(!f)return false;
 bool ok=fread(coast,1,bytes,f)==bytes;fclose(f);if(!ok)return false;
 GSPGPU_FlushDataCache(coast,bytes);
 f=fopen("romfs:/cloud.bin","rb");if(!f)return false;
 ok=fread(cloud.data,1,65536,f)==65536;fclose(f);
 C3D_TexSetFilter(&cloud,GPU_LINEAR,GPU_LINEAR);C3D_TexSetWrap(&cloud,GPU_REPEAT,GPU_REPEAT);C3D_TexFlush(&cloud);return ok;
}
static void cloudMask(bool active){
 C3D_TexEnv *e=C3D_GetTexEnv(2);C3D_TexEnvInit(e);
 if(active){
  C3D_TexBind(1,&cloud);
  C3D_TexEnvSrc(e,C3D_RGB,GPU_PREVIOUS,GPU_TEXTURE1,0);C3D_TexEnvFunc(e,C3D_RGB,GPU_MODULATE);
  C3D_FVUnifSet(GPU_VERTEX_SHADER,driftLoc,.00025f,.00025f,fmodf(clockGame*.009f,1),fmodf(clockGame*.004f,1));
 }
}
#include "glass.h"
static V *glass,*goomba[2][2];static s16 *gposes;
static bool gReady[2];
static void extraModels(void){
 FILE *f=fopen("romfs:/kuribo.bin","rb");
 if(!f)return;
 for(int a=0;a<2;a++)for(int b=0;b<2;b++){
  V *v=goomba[a][b]=linearAlloc(5118*sizeof(V));if(!v){fclose(f);return;}
  rewind(f);if(fread(v,sizeof(V),5118,f)!=5118){fclose(f);return;}
 }
 gposes=malloc(32*5118*6);if(gposes&&fread(gposes,5118*6,32,f)!=32){free(gposes);gposes=NULL;}fclose(f);
}
static void glassScene(void){
 static int last=-1;if(last==level)return;
 if(glass){C3D_FrameSync();linearFree(glass);glass=NULL;}
 last=level;if(level!=1&&level!=2)return;
 int start=level==1?0:3283200,bytes=level==1?3283200:GLASS_BYTES-start;
 FILE *f=fopen("romfs:/glass.bin","rb");if(!f)return;
 glass=linearAlloc(bytes);
 if(glass&&(fseek(f,start,SEEK_SET)||fread(glass,1,bytes,f)!=bytes)){linearFree(glass);glass=NULL;}
 if(glass)GSPGPU_FlushDataCache(glass,bytes);
 fclose(f);
}
static void drawGoomba(bool pressed){
 V *v=goomba[frameID][pressed];
 if(!gReady[pressed]){
  float phase=pressed?24+fminf(7,8*(1-stompTime/.35f)):fmodf(clockGame*36,24);
  int a=(int)phase,b=pressed?(a<31?a+1:31):(a+1)%24;float f=phase-a;
  s16 *pa=gposes+a*5118*3,*pb=gposes+b*5118*3;
  for(int k=0;k<5118;k++){
   v[k].x=(pa[0]+(pb[0]-pa[0])*f)/32;
   v[k].y=(pa[1]+(pb[1]-pa[1])*f)/32*(pressed?stompTime/.45f:1);
   v[k].z=(pa[2]+(pb[2]-pa[2])*f)/32;pa+=3;pb+=3;
  }
  GSPGPU_FlushDataCache(v,5118*sizeof(V));gReady[pressed]=true;
 }
 streams(v);Batch b={.first=0,.num=4488,.tex=NT+58};draw(&b);
 b.first=4488;b.num=630;b.tex++;draw(&b);streams(verts);
}
#include "iconDraw6.h"
static void instance(int kind,float px,float py,float pz,float angle,float scale,float lean){
 float dist=fabsf(pz-z)+.5f*fabsf(px-x);
 int lod=dist>900?2:dist>500?1:0;
 bool pressed=kind==36;if(pressed)kind=5;
 int alt=(kind==18||kind==19||kind==22)?30+(kind==22?16:(kind-18)*8)+(int)(clockGame*(kind==22?2.66667f:16.55f))%8:kind==32?0:kind==33?1:kind==20?2:kind==21?3:kind==34?4:kind==35?5:
 (kind==5||kind==6)?6+(kind-5)*12+(int)(clockGame*18)%12:-1;
 int *range=alt>=0?detailG[alt]:(kind==5||kind==6)?walkRange[(kind-5)*8+((int)(clockGame*12)&7)]:ranges[kind*3+lod];
 C3D_Mtx m=view;Mtx_Translate(&m,px,py,pz,true);
 Mtx_RotateY(&m,angle,true);Mtx_RotateX(&m,lean,true);
 if(scale!=1)Mtx_Scale(&m,scale,scale,scale);
 matrix(&m);
 if(drawIcon6(kind))return;
 if((kind==5||kind==36)&&gposes&&dist<1700){drawGoomba(pressed);return;}
 if(alt>=0)streams(details);
 for(int j=range[0];j<range[1];j++)draw((alt>=0?detailB:batch)+j);
 if(alt>=0)streams(verts);
}
#include "cast.h"
#include "riverdraw.h"
static void mapRoads(void){
 V *v=panel[frameID]+2400;int n=0;
 for(unsigned i=0;i<sizeof paths/sizeof *paths;i++){
  Walkway r=paths[i];float a=r.X-r.x,b=r.Z-r.z,len=hypotf(a,b);
  for(unsigned j=0;j<sizeof roadPiece6/sizeof *roadPiece6;j++){
   V q=roadPiece6[j];float u=q.z*.01f,w=q.x/len;
   q.x=r.x+a*u+b*w;q.z=r.z+b*u-a*w;q.y+=r.h+(r.H-r.h)*u+1;
   v[n++]=q;
  }
 }
 GSPGPU_FlushDataCache(v,n*sizeof(V));streams(v);matrix(&view);C3D_TexBind(0,&textures[0]);bound=0;
 C3D_DepthTest(true,GPU_GEQUAL,GPU_WRITE_ALL);C3D_DrawArrays(GPU_TRIANGLES,0,n);
}
static void shadow(void){
 static const float circle[]={1,.7071,0,-.7071,-1,-.7071,0,.7071,1,.7071,0};
 V *v=panel[frameID]+3000;int n=0;
 for(int i=level==3&&castReady?-4:-1;i<NO&&n<768;i++){
  float px=x,pz=z,g=y,r=51*growth();
  if(i< -1){
   float a=clockGame*.53f+(-i-2)*.85f;px=2410+630*cosf(a);pz=2890+590*sinf(a);g=floorAt(px,pz,150);if(g< -50)g=0;
  }else if(i<0){
   if(ride>=0||swimming)continue;
   if(!grounded){g=floorAt(x,z,y+6);if(y-g>850)continue;r=fmaxf(23,r-(y-g)*.04f);}
  }else{
   Obj q=obj[i];int t=q.type;
   if(dead[i]||q.level!=level||!(t==5||t==6||t==14||t==15||t==20||t==21))continue;
   px=q.x;pz=q.z;g=q.y;r=treetop(t)?180:t==14?76:56;
   if(distance2(px,pz)>3000*3000||!inView(px-r,g-5,pz-r,px+r,g+10,pz+r))continue;
  }
  float ext=i<0?growth()*1.4f:1.25f;
  float sx=0,sz=0;
  if(i==-1&&(level==1||level==2)){
   float ex=terrainAt(px+35,pz,g+30,false)-g,ez=terrainAt(px,pz+35,g+30,false)-g;
   if(fabsf(ex)<26)sx=ex/35;
   if(fabsf(ez)<26)sz=ez/35;
  }
  g+=r*(sx*.3f-sz*.23f);px+=r*.3f;pz-=r*.23f;
  for(int a=0;a<8;a++)for(int k=0;k<3;k++){
   int j=a+k-1;
   v[n++]=(V){px+(k?r*circle[j]*ext:0),g+5+(k?r*(circle[j]*ext*sx+circle[j+2]*sz):0),pz+(k?r*circle[j+2]:0),{18,24,39,k?28:150},0,0};
  }
 }
 if(n){
  GSPGPU_FlushDataCache(v,n*sizeof(V));streams(v);matrix(&view);C3D_TexBind(0,&textures[0]);bound=0;
  C3D_DepthTest(true,GPU_GEQUAL,GPU_WRITE_COLOR);C3D_DrawArrays(GPU_TRIANGLES,0,n);C3D_DepthTest(true,GPU_GEQUAL,GPU_WRITE_ALL);
 }
}
#include "particles.h"

#include "cine.h"
static bool simpleTitle;
static void render(float dt,bool moving){
 frameID^=1;gReady[0]=gReady[1]=false;glassScene();
 cy=cosf(azimuth);sy=sinf(azimuth);

 bool cave=level==2&&x<30000;
 tilt=pitch;sn=sinf(tilt);cs=cosf(tilt);
 width=tanf(camFov*.008726646f)*400.f/240;frustum();
 Mtx_PerspTilt(&view,camFov*.017453293f,400.f/240,40,11400,false);
 Mtx_Translate(&view,0,0,-camDist,true);
 Mtx_RotateX(&view,tilt,true);Mtx_RotateY(&view,azimuth,true);Mtx_Translate(&view,-centerX,-camY,-centerZ,true);
 if(!C3D_FrameBegin(C3D_FRAME_SYNCDRAW))return;
 C3D_RenderTargetClear(target,C3D_CLEAR_ALL,screen==7?0x811a24ff:screen==8?0x211a58ff:cave?0x252548ff:0x69cfffff,0);
 C3D_FrameDrawOn(target);C3D_FVUnifSet(GPU_VERTEX_SHADER,flowLoc,0,0,0,0);atmosphere(false);
 if(screen==7&&cine.f){drawCine();overlay();C3D_FrameEnd(GX_CMDLIST_FLUSH);return;}
 if(screen==8){drawCine();C3D_FrameEnd(GX_CMDLIST_FLUSH);return;}
 if(simpleTitle&&level==3){overlay();C3D_FrameEnd(0);return;}
 if(!cave){sky();}
 atmosphere(true);streams(verts);C3D_DepthTest(true,GPU_GEQUAL,GPU_WRITE_ALL);bound=-1;drawn=faces=0;matrix(&view);
 cloudMask(level==1||level==0||level==3);
 for(int i=STATIC_START;i<NB;i++){
  const Batch *b=batch+i;
  if(!b->num||b->level!=level||!inView(b->x,b->y,b->z,b->X,b->Y,b->Z))continue;
  if(cave&&b->y>y+760&&b->z>z-750)continue;
  draw(b);
 }
 cloudMask(false);
 for(int j=0;j<NO;j++){
  Obj o=obj[j];int t=o.type;
  if(dead[j]||o.level!=level){if(stompTime>0&&j==stompID&&t==5&&gposes)instance(36,o.x,o.y,o.z,0,1,0);continue;}
  float r=(t==12||t==13||t>=23)?425:t==11?810:(t==17||t==20||t==21)?1200:230;
  if(!inView(o.x-r,o.y-r,o.z-r,o.x+r,o.y+r,o.z+r))continue;
  float a=t==2||t==3?clockGame*3:t==5||t==6?(cosf(clockGame*1.7f+j)>0?1.32f:-1.32f):0;
  float bob=t==3?12*sinf(clockGame*3):0;
  if(t==32&&bounce[j]>0){
   float f=fminf(1,(clockGame-bounce[j])*4);bob+=32*sinf(3.14159f*f);
   instance(4,o.x,o.y+115*f,o.z+80*f,clockGame*3,f,0);
  }

  if((t==18||t==19||t==22)&&distance2(o.x,o.z)>2400*2400)continue;
  instance(t,o.x,o.y+bob,o.z,a,1,0);
 }
 if(level==1&&!megaTaken&&inView(10800,2200,-6250,11100,2450,-5950))instance(33,10950,2200,-6100,clockGame,1,0);
 atmosphere(false);if(!level){mapRoads();drawBridge6();}riverDraw(false);if(level!=5||riverState!=1)shadow();animate(dt);castDraw();
 C3D_DepthTest(true,GPU_GEQUAL,GPU_WRITE_COLOR);
 riverDraw(true);
 if(level==1||level==0){
  C3D_FVUnifSet(GPU_VERTEX_SHADER,flowLoc,fmodf(clockGame*.036f,1),fmodf(clockGame*.018f,1),0,0);
  if(level==1){
   if(inView(-2800,1790,2490,1960,1810,4510))instance(34,270,1800,3410,0,1,0);
   if(inView(9450,660,-3620,10170,680,-2890))instance(35,14550,550,-4400,0,1,0);
  }
  streams(coast);matrix(&view);
  if(!level){
   C3D_TexBind(0,&textures[NT+48+9]);C3D_DrawArrays(GPU_TRIANGLES,SEA_FIRST,SEA_COUNT);
  }else{
   C3D_FVUnifSet(GPU_VERTEX_SHADER,flowLoc,clockGame*.07f,0,0,0);
   C3D_TexBind(0,&textures[NT+48+8]);C3D_DrawArrays(GPU_TRIANGLES,0,SEA_FIRST);
  }
  C3D_FVUnifSet(GPU_VERTEX_SHADER,flowLoc,0,0,0,0);
 }
 streams(verts);matrix(&view);bound=-1;
 if(level==1||level==2){
  static int order[NB];static float dep[NB];int count=0;
  int end=glass?sizeof glassB/sizeof *glassB:NB;
  if(glass)streams(glass);
  for(int j=glass?0:STATIC_START;j<end;j++){
   const Batch *b=glass?glassB+j:batch+j;
   if(b->level!=(glass?level:level+10)||!b->num||!inView(b->x,b->y,b->z,b->X,b->Y,b->Z))continue;
   float depth=(b->x+b->X)*(-sy*cs)+(b->y+b->Y)*sn+(b->z+b->Z)*cy*cs;
   int k=count++;while(k&&dep[k-1]>depth){order[k]=order[k-1];dep[k]=dep[k-1];k--;}
   dep[k]=depth;order[k]=j;
  }
  for(int j=0;j<count;j++){
   Batch piece=glass?glassB[order[j]]:batch[order[j]];
   if(glass&&level==2)piece.first-=3283200/sizeof(V);
   draw(&piece);
  }
 }
 dust(dt);overlay();
 C3D_FrameEnd(GX_CMDLIST_FLUSH);
}
static void progress(const char *msg){
 FILE *log=fopen("sdmc:/3ds/WorldNative-boot.txt","w");
 if(!log)log=fopen("sdmc:/WorldNative-boot.txt","w");
 if(log){fprintf(log,"%s\n",msg);fclose(log);}
}
static int fail(const char* reason){
 progress(reason);
 consoleInit(GFX_TOP,NULL);printf("\n%s\nSTART exits",reason);
 gfxFlushBuffers();gfxSwapBuffers();while(aptMainLoop()){hidScanInput();if(hidKeysDown()&KEY_START)break;gspWaitForVBlank();}
 gfxExit();return 1;
}
int main(void){
 gfxInitDefault();memset(gfxGetFramebuffer(GFX_BOTTOM,GFX_LEFT,NULL,NULL),0,320*240*3);gfxSetDoubleBuffering(GFX_BOTTOM,false);
 bool newer=false;APT_CheckNew3DS(&newer);if(!newer)return fail("New 3DS mode required");
 osSetSpeedupEnable(true);
 if(R_FAILED(romfsInit()))return fail("Cannot mount RomFS");
 pack=fopen("romfs:/assets.bin","rb");if(!pack)return fail("Missing assets");
 progress("Reading title");setvbuf(pack,NULL,_IONBF,0);

 if(!asset(gfxGetFramebuffer(GFX_TOP,GFX_LEFT,NULL,NULL),0,LEN_title))return fail("Title read failed");
 gfxFlushBuffers();gfxSwapBuffers();gspWaitForVBlank();
#if defined(COURSE_TEST)&&!defined(CAMPAIGN)
 for(int i=0;i<3;i++)cleared[i]=0x3fb;
 save();
#else
 FILE *f=fopen(SAVEFILE,"rb");if(f){setvbuf(f,NULL,_IONBF,0);if(fread(cleared,sizeof cleared,1,f)!=1)memset(cleared,0,sizeof cleared);if(fread(bestStars,sizeof bestStars,1,f)!=1)memset(bestStars,0,sizeof bestStars);
  if(fread(fileHero,sizeof fileHero,1,f)!=1)memset(fileHero,0,sizeof fileHero);
  if(fread(fileLives,sizeof fileLives,1,f)!=1)for(int j=0;j<3;j++)fileLives[j]=5;
  if(fread(fileLoss,sizeof fileLoss,1,f)!=1)memset(fileLoss,0,sizeof fileLoss);
  if(fread(fileCoins,sizeof fileCoins,1,f)!=1)memset(fileCoins,0,sizeof fileCoins);
  for(int j=0;j<3;j++){if((unsigned)fileHero[j]>4)fileHero[j]=0;if(fileLives[j]<1||fileLives[j]>999)fileLives[j]=5;}
  fclose(f);}
#endif
 progress("Initializing GPU");
 if(!C3D_Init(0x100000))return fail("GPU init failed");
 target=C3D_RenderTargetCreate(240,400,GPU_RB_RGBA8,GPU_RB_DEPTH24_STENCIL8);
 if(!target)return fail("Target allocation failed");
 C3D_RenderTargetSetOutput(target,GFX_TOP,GFX_LEFT,GX_TRANSFER_IN_FORMAT(GX_TRANSFER_FMT_RGBA8)|GX_TRANSFER_OUT_FORMAT(GX_TRANSFER_FMT_RGB8));
 DVLB_s *bin=DVLB_ParseFile((u32*)view_shbin,view_shbin_size);
 shaderProgram_s program;shaderProgramInit(&program);shaderProgramSetVsh(&program,&bin->DVLE[0]);C3D_BindProgram(&program);
 driftLoc=shaderInstanceGetUniformLocation(program.vertexShader,"drift");
 C3D_FVUnifSet(GPU_VERTEX_SHADER,driftLoc,0,0,0,0);
 flowLoc=shaderInstanceGetUniformLocation(program.vertexShader,"flow");
 hazeLoc=shaderInstanceGetUniformLocation(program.vertexShader,"haze");
 uniformLoc=shaderInstanceGetUniformLocation(program.vertexShader,"projection");
 progress("R5 reading details");
 if(!readSea())return fail("Water material load failed");
 if(!menuLoad())return fail("Menu data unavailable");
 if(!readDetails())return fail("Detail load failed");
 progress("R5 reading geometry");
 verts=linearAlloc(LEN_vertices);
 if(!asset(verts,OFF_vertices,LEN_vertices)||!asset(batch,OFF_batches,LEN_batches)||!asset(initial,OFF_objects,LEN_objects)||!asset(ranges,OFF_groups,LEN_groups))return fail("Geometry load failed");
 GSPGPU_FlushDataCache(verts,LEN_vertices);
 progress("Reading textures");
 for(int i=0;i<NT;i++){
  if(!C3D_TexInit(&textures[i],128,128,GPU_RGB565)||!asset(textures[i].data,OFF_textures+32768*i,32768))return fail("Texture load failed");
  C3D_TexSetWrap(&textures[i],GPU_REPEAT,GPU_REPEAT);C3D_TexSetFilter(&textures[i],GPU_LINEAR,GPU_LINEAR);C3D_TexFlush(&textures[i]);
 }
 C3D_AttrInfo *a=C3D_GetAttrInfo();AttrInfo_Init(a);
 AttrInfo_AddLoader(a,0,GPU_FLOAT,3);AttrInfo_AddLoader(a,1,GPU_UNSIGNED_BYTE,4);AttrInfo_AddLoader(a,2,GPU_FLOAT,2);
 C3D_BufInfo *buf=C3D_GetBufInfo();BufInfo_Init(buf);BufInfo_Add(buf,verts,sizeof(V),3,0x210);
 C3D_CullFace(GPU_CULL_NONE);C3D_DepthTest(true,GPU_GEQUAL,GPU_WRITE_ALL);
 C3D_TexEnv *env=C3D_GetTexEnv(0);C3D_TexEnvInit(env);
 C3D_TexEnvSrc(env,C3D_Both,GPU_TEXTURE0,GPU_PRIMARY_COLOR,0);C3D_TexEnvFunc(env,C3D_Both,GPU_MODULATE);
 progress("Loading animation");
 for(int i=0;i<2;i++){
  panel[i]=linearAlloc(3800*sizeof(V));animated[i]=linearAlloc(16000*sizeof(V));
  tracks[i]=malloc(i?LEN_anim1:LEN_anim0);indices[i]=malloc(i?LEN_indices1:LEN_indices0);
  if(!panel[i]||!animated[i]||!asset(tracks[i],i?OFF_anim1:OFF_anim0,i?LEN_anim1:LEN_anim0)||
    !asset(indices[i],i?OFF_indices1:OFF_indices0,i?LEN_indices1:LEN_indices0))return fail("Animation memory");
 }
 FILE *uiFile=fopen("romfs:/ui.bin","rb");
 if(!uiFile||!C3D_TexInit(&atlas,512,1024,GPU_RGBA8)||fread(atlas.data,1,2097152,uiFile)!=2097152)return fail("UI memory");
 fclose(uiFile);C3D_TexSetFilter(&atlas,GPU_LINEAR,GPU_LINEAR);C3D_TexFlush(&atlas);
 C3D_AlphaBlend(GPU_BLEND_ADD,GPU_BLEND_ADD,GPU_SRC_ALPHA,GPU_ONE_MINUS_SRC_ALPHA,GPU_ONE,GPU_ZERO);
 hidScanInput();simpleTitle=(hidKeysHeld()&KEY_L)!=0;
 progress("R5 title camera");
 selected=1;screen=0;load(3);x=1750;y=0;z=2120;
 follow(.016f,(circlePosition){0});
 progress("R5 GPU clear");
 if(!C3D_FrameBegin(0))return fail("GPU queue failed");
 C3D_RenderTargetClear(target,C3D_CLEAR_ALL,0x69cfffff,0);
 if(!C3D_FrameDrawOn(target))return fail("Output target failed");
 C3D_FrameEnd(0);
 progress("R5 waiting for display");
 if(!C3D_FrameBegin(0))return fail("Display transfer failed");
 progress("R5 logo draw");
 C3D_RenderTargetClear(target,C3D_CLEAR_ALL,0x69cfffff,0);
 C3D_FrameDrawOn(target);
 C3D_FVUnifSet(GPU_VERTEX_SHADER,flowLoc,0,0,0,0);
 atmosphere(false);overlay();C3D_FrameEnd(0);
 progress("R5 logo submitted");
 if(!C3D_FrameBegin(0))return fail("Logo transfer failed");
 C3D_FrameEnd(0);
 progress(simpleTitle?"R5 simple title":"R5 3D title");
 render(.016f,false);
 progress("R5 title submitted");
 render(.016f,false);
 
 progress("Loading title characters");castReady=loadCast();
 progress("Initializing C stick");
 hasC=R_SUCCEEDED(irrstInit());
 progress("Initializing audio");
 pcm=linearAlloc(LEN_Field01);sound=pcm&&R_SUCCEEDED(ndspInit());
 selected=1;screen=0;load(3);music(5);
 if(sound){
  effects=linearAlloc(SFX_SIZE);FILE *fxf=fopen("romfs:/fx.bin","rb");
  if(!fxf||!effects||fread(effects,1,SFX_SIZE,fxf)!=SFX_SIZE){if(effects)linearFree(effects);effects=NULL;}
  if(fxf)fclose(fxf);
  if(effects){DSP_FlushDataCache(effects,SFX_SIZE);}
 }
 progress(sound?"Running with DSP":"Running without DSP");
 u64 last=svcGetSystemTick();bool started=false;
 while(aptMainLoop()){
  hidScanInput();u32 down=hidKeysDown(),held=hidKeysHeld();if(screen==0&&(down&KEY_START))break;
  circlePosition p;hidCircleRead(&p);
  u64 now=svcGetSystemTick();float raw=(float)(now-last)/SYSCLOCK_ARM11;last=now;
  static int frames,slow,lastStage=-1;static float seconds,cpu,gpu,worst;
  if(level!=lastStage||screen!=2||intro>0||pan>0){
   frames=slow=0;seconds=cpu=gpu=worst=0;lastStage=level;
  }else if(frames<600){
   seconds+=raw;worst=fmaxf(raw,worst);slow+=raw>.034f;
   cpu+=C3D_GetProcessingTime();gpu+=C3D_GetDrawingTime();
   if(++frames==600){
    FILE *stats=fopen("sdmc:/WorldNative-R3-timing.csv","a");
    if(stats){fprintf(stats,"%d,600,%.2f,%.2f,%.2f,%.2f,%d\n",level,600.f/seconds,cpu/600,gpu/600,worst*1000,slow);fclose(stats);}
    last=svcGetSystemTick();
   }
  }
  float dt=fminf(raw,.05f);
  int prev=screen,old=level;
  circlePosition stick={0};if(hasC){irrstScanInput();irrstCstickRead(&stick);}
  if(!started){effect(9);started=true;}
  if(screen==1&&fileDrop>0){fileDrop-=dt;if(fileDrop<=0)effect(27);}
  menuAge+=dt;returnFade=fmaxf(0,returnFade-dt);
  if(screen==8){
   cine.time+=fminf(raw,.15f);
   if((down&KEY_START)||(cine.time*60>=ch.frames&&(cine.part>=3||!openCine(cine.part+1)))){
    closeCine();screen=2;load(0);returnFade=.5f;
   }
  }else if(screen==7){
   if(lostTime==0){if(hero==0)openCine(4);else scoreCine(2);}
   lostTime+=dt;clockGame+=dt;cine.time+=dt;
   bool end=false;
   if(cine.f){
    if(cine.part==4&&cine.time*60>=ch.frames)openCine(5);
    else if(cine.part==5){if(down&KEY_A)openCine(6);else if(cine.time*60>=ch.frames)cine.time=0;}
    else if(cine.part==6&&cine.time*60>=ch.frames)end=true;
   }else end=lostTime>6||(lostTime>1.7f&&(down&KEY_A));
   if(end||(down&KEY_START)){closeCine();lives=5;screen=2;load(0);returnFade=.52f;}
  }else
#ifdef COURSE_TEST
  if(screen==6){
   if(down&KEY_B)screen=2;
   else if(down&KEY_A){load(catalog[cursor].id);if(level){screen=2;intro=2.6f;}}
   else if(down&(KEY_DUP|KEY_DDOWN|KEY_DLEFT|KEY_DRIGHT)){
    int w=catalog[cursor].world,dir=down&(KEY_DUP|KEY_DLEFT)?-1:1;
    do{cursor=(cursor+dir+(int)COURSE_COUNT)%(int)COURSE_COUNT;}while((down&(KEY_DLEFT|KEY_DRIGHT))&&w==catalog[cursor].world);
    if(down&KEY_DLEFT)while(cursor&&catalog[cursor-1].world==catalog[cursor].world)cursor--;
   }
  }else if(screen==2&&intro<=0&&pan<=0&&enter<=0&&(down&KEY_SELECT)){
   if(!level){screen=6;}
#ifndef CAMPAIGN
   else {flying=!flying;speedY=vx=vz=air=0;grounded=false;}
#endif
  }else if(screen==2&&flying&&!(down&KEY_START)){
   float dx=p.dx*dt*16,dz=-p.dy*dt*16;
   x+=dx*cosf(azimuth)-dz*sinf(azimuth);z+=dx*sinf(azimuth)+dz*cosf(azimuth);
   y+=dt*1900*((!!(held&KEY_R))-(!!(held&KEY_L)));clockGame+=dt;age+=dt;
  }else
#endif
  if(screen==5){
   if(down&KEY_X){previewParty=!previewParty;effect(24);}
   else if(down&KEY_B){screen=intro>0?2:1;effect(13);}
   else if(down&(KEY_LEFT|KEY_RIGHT)){pick=(pick+(down&KEY_LEFT?4:1))%5;previewParty=false;effect(24);}
   else if(down&KEY_A){
    if(pick==0&&!routeData)readRoutes();
    if(!goomba[0][0])extraModels();
    if(!setPlayer(pick))return fail("Player data error");
    screen=2;
    if(intro<=0){selected=1;cat=false;
     if((!cleared[slot]||(held&KEY_Y))&&openCine(0))screen=8;
     else load(0);
    }effect(25);
   }
  }else if(screen==4){
   if(down&(KEY_UP|KEY_DOWN)){choice^=1;effect(29);}
   if(down&(KEY_START|KEY_B|KEY_A)){
    if((down&KEY_A)&&choice){if(level)load(0);else{setPlayer(0);load(3);music(5);screen=0;}effect(28);}
    else effect(12);
    if(screen==4)screen=2;
    if(sound)ndspChnSetPaused(0,false);
   }
  }else if(screen==2&&(down&KEY_START)&&intro<=0&&enter<=0&&pan<=0){
   screen=4;choice=0;effect(11);if(sound)ndspChnSetPaused(0,true);
  }else if(intro>0){
   if(down&KEY_B){pick=hero;screen=5;effect(15);}else intro-=dt;if(intro<=0||down&KEY_A){intro=0;pan=1;effect(3);}
  }else if(pan>0){pan=fmaxf(0,pan-dt*.9f);resetView=true;}else if(screen==0||screen==1){
   clockGame+=dt;age+=dt;x=1750+520*sinf(clockGame*.65f);z=2120;float h=floorAt(x,z,150);
   y=h>-90?h:1;grounded=true;runSpeed=420;yaw=cosf(clockGame*.65f)>0?1.57f:-1.57f;
   if(screen==0){if(down&KEY_A){screen=1;fileMode=0;fileDrop=.21f;effect(10);}}
   else{
    if(down&KEY_B){if(fileMode)fileMode=0;else screen=0;effect(13);}
    else if(fileMode<2&&(down&(KEY_LEFT|KEY_RIGHT))){slot=(slot+(down&KEY_LEFT?2:1))%3;effect(14);}
    else if((down&KEY_X)&&!fileMode&&cleared[slot]){fileMode=1;sourceSlot=slot;slot=(slot+1)%3;effect(30);}
    else if((down&KEY_Y)&&!fileMode&&cleared[slot]){fileMode=2;effect(30);}
    else if(down&KEY_A){
     if(!fileMode){pick=fileHero[slot];lives=fileLives[slot];previewParty=false;screen=5;effect(26);}
     else if(fileMode==1&&slot==sourceSlot){effect(13);}
     else if(fileMode==1&&cleared[slot]){fileMode=3;effect(30);}
     else{
      if(fileMode==2){
       cleared[slot]=fileHero[slot]=fileLoss[slot]=fileCoins[slot]=0;fileLives[slot]=5;memset(bestStars[slot],0,sizeof bestStars[slot]);
      }else{
       cleared[slot]=cleared[sourceSlot];fileHero[slot]=fileHero[sourceSlot];fileLives[slot]=fileLives[sourceSlot];fileLoss[slot]=fileLoss[sourceSlot];fileCoins[slot]=fileCoins[sourceSlot];
       memcpy(bestStars[slot],bestStars[sourceSlot],sizeof bestStars[slot]);
      }
      save();fileMode=0;effect(30);
     }
    }
   }
  }else if(screen==3){
   finish+=dt;clockGame+=dt;
   if(finish<.85f){y=fmaxf(poleY,y-1300*dt);yaw=-1.57f;}
   else{yaw=0;y=poleY;if(finish<1.35f){x+=300*dt;y+=140*sinf((finish-.85f)*6.2831853f);}}
   if(finish>=4.8f||(finish>2&&(down&KEY_A))){load(0);screen=2;returnFade=.52f;}
  }
  else{
   int steps=dt>.034f?3:dt>.018f?2:1;
   for(int i=0;i<steps;i++){step(dt/steps,held,i?0:down,p);if(level!=old||screen!=prev)break;}
  }
  if(screen!=prev)menuAge=0;
  if(screen!=4)follow(dt,screen==2&&intro<=0?stick:(circlePosition){0});
  render(screen==4?0:dt,abs(p.dx)+abs(p.dy)>30);

 }
 if(sound){ndspChnWaveBufClear(0);ndspExit();}if(effects)linearFree(effects);if(pcm)linearFree(pcm);
 closeCine();C3D_FrameSync();if(glass)linearFree(glass);free(gposes);for(int i=0;i<2;i++)for(int k=0;k<2;k++)if(goomba[i][k])linearFree(goomba[i][k]);linearFree(coast);C3D_TexDelete(&cloud);linearFree(details);free(routeData);if(hasC)irrstExit();C3D_TexDelete(&menuAtlas);C3D_TexDelete(&atlas);for(int j=0;j<2;j++){free(tracks[j]);free(indices[j]);linearFree(animated[j]);linearFree(panel[j]);}for(int i=0;i<NT;i++)C3D_TexDelete(&textures[i]);
 for(int i=0;i<2;i++)free(custom[i]);
 for(int i=NT;i<NT+72;i++)if(textures[i].data)C3D_TexDelete(&textures[i]);
 for(int i=0;i<3;i++){free(guests[i].movement);for(int j=0;j<2;j++)if(guests[i].buffer[j])linearFree(guests[i].buffer[j]);}
 shaderProgramFree(&program);DVLB_Free(bin);C3D_Fini();linearFree(verts);
 fclose(pack);romfsExit();gfxExit();return 0;
}






