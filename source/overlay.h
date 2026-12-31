#include "layout.h"
static C3D_Tex atlas;
static V *panel[2],*digits;
static int pen,frameID;


static void streams(V *v){
 C3D_BufInfo *buf=C3D_GetBufInfo();BufInfo_Init(buf);BufInfo_Add(buf,v,sizeof(V),3,0x210);
}
static void rect(float px,float py,float w,float h,int u,int v,int tw,int th,u32 color){
 const int ix[]={0,1,2,0,2,3};
 if(pen>2400-6)return;
 for(int i=0;i<6;i++){
  int k=ix[i],r=k==1||k==2,d=k>=2;
  digits[pen++]=(V){px+w*r,py+h*d,0,{color>>24,color>>16,color>>8,color},(u+r*tw)/512.f,1-(v+d*th)/1024.f};
 }
}
#define WHITE 0xffffffff
#define INK 0x342c40ff
#define RED 0xe61624ff
#define GOLD 0xffde24ff
static void solid(float x,float y,float w,float h,u32 color){rect(x,y,w,h,4,1008,4,4,color);}
static void textline(float mid,float y,float h,const char *s,u32 col){
 float scale=h/22.f,x=mid;
 for(const char *t=s;*t;t++)if(*t>=32&&*t<127)x-=advances[*t-32]*scale*.5f;
 for(;*s;s++){
  int i=*s-32;if(i<0||i>94)continue;
  if(i)rect(roundf(x),roundf(y),24*scale,24*scale,i%16*26+1,490+i/16*26+1,24,24,col);
  x+=advances[i]*scale;
 }
}
static void headline(float mid,float y,float h,const char *s,u32 col){
 float x=mid-strlen(s)*h*.47f;
 for(;*s;s++,x+=h*.94f){
  if(*s==' ')continue;
  if(*s=='-'){solid(x+1,y+h*.39f,h*.8f,h*.31f,WHITE);solid(x+2,y+h*.39f+1,h*.8f-2,h*.31f-2,col);continue;}
  int j=*s=='-'?36:*s<='9'?*s-'0':*s-'A'+10;
  for(int i=0;i<3;i++){
   float e=i==0?1.8f:i==1?1:0;
   rect(x-e,y-e+(i==0?1:0),h+2*e,h+2*e,j%16*32,280+j/16*32,32,32,i==0?INK:i==1?WHITE:col);
  }
 }
}
// One texel per pixel. The four type sizes use independent baselines and advances.
static void hudGlyph(int x,int y,int row,int glyph){
 static const int top[]={894,920,944,962},size[]={24,22,16,18};
 int w=size[row];rect(x,y,w,w,122+25*glyph,top[row],w,w,WHITE);
}
static void hudNumber(int x,int y,int row,int count,int value){
 static const int advance[]={19,17,13,15};
 while(count-->0){hudGlyph(x+advance[row]*count,y,row,value%10);value/=10;}
}
static void portrait(float x,float y,float size){rect(x,y,size,size,hero*64,420,62,62,WHITE);}
#include "menus5.h"
static void overlay(void){
 digits=panel[frameID];pen=0;
 static const char *names[]={"","Super Bell Hill","Koopa Troopa Cave","","Mount Beanpole","Plessie's Plunging Falls","Switch Scramble Circus","Bowser's Highway Showdown","Chargin' Chuck Blockade","Captain Toad Goes Forth","Toad House"};
 const char *name=names[level<=10?level:0];
 static const char *worlds[]={"","WORLD 1-1","WORLD 1-2","","WORLD 1-3","WORLD 1-4","WORLD 1-5","WORLD 1-CASTLE","WORLD 1-A","WORLD 1","WORLD 1"};
 const char *world=worlds[level<=10?level:0];
 int frame=(int)fminf(120,menuAge*60);
#ifdef COURSE_TEST
 char heading[52];const Course *course=catalog+cursor;
 snprintf(heading,sizeof heading,"WORLD %d-%d",course->world,course->stage);
 if(level>10){name=course->label;world=heading;}
 if(screen==6){
  solid(0,0,400,240,0x101933ec);
  headline(200,26,19,heading,RED);
  textline(200,88,14,course->label,WHITE);
  snprintf(heading,sizeof heading,"Green Stars   %d      Stamps   %d",course->green,course->stamp);textline(200,117,11,heading,GOLD);
  textline(200,155,12,"Left / Right   World     Up / Down   Course",WHITE);
  textline(200,190,14,"A   Enter       B   Back",WHITE);
 }else
#endif
 if(screen==7){
  solid(0,0,400,240,0x18041366);textline(200,32,26,"GAME OVER",WHITE);
  if(lostTime>4.75f)textline(200,198,15,"A  Continue",WHITE);
 }else if(screen==0){
  float t=clampf((age-2.f)*1.6f,0,1);
  rect(96-86*t,25-logoMove[frame]*.3125f+19-28*t,220-105*t,151-72*t,0,0,400,274,WHITE);
  textline(200,186,15,"A  Start",WHITE);textline(200,185,15,"A  Start",0xb91320ff);
  textline(200,222,9,"(C) 2013 Nintendo",WHITE);
 }else if(screen==5){
  drawRoster();
 }else if(screen==1){
  drawFiles(frame);
 }else if(screen==3){
  if(finish>1.35f)headline(200,44,24,"COURSE CLEAR",GOLD);
 }else if(screen==4){
  drawPause();
 }else if(intro>0){
  solid(0,0,400,240,0xb92800ff);int t=(int)clampf((2.6f-intro)*60,0,110);headline(200+.3125f*worldMove[t],60,23,world,RED);
  textline(200+.3125f*nameMove[t],99,15,name,WHITE);
  rect(38,215,85,25,240,780,112,106,RED);portrait(45,204,34);
  textline(100,222,10,"B Change",WHITE);
 }else if(level){
  rect(6,4,34,34,122+hero*36,984,34,34,WHITE);
  hudNumber(38,17,3,lives>9?2:1,lives);
  hudGlyph(7,37,1,10);hudNumber(27,37,1,coins>=10?2:1,coins);
  for(int j=0;j<3;j++)hudGlyph(6+j*18,60,3,j<stars?13:14);
  hudGlyph(308,6,0,11);hudNumber(332,6,0,3,(int)remain);
  hudNumber(313,31,2,6,score);
  rect(374,49,18,17,360,780,112,106,0xffffffce);
 }else if(screen==2){
  drawWorld();
 }
 bool fresh=screen==1||screen==4||screen==5||(screen==2&&!level&&intro<=0);
 float fade=returnFade>0?returnFade/.52f:screen==3?(finish-4.35f)*2.23f:0;
 if(fade>0){if(fresh)block5(0,0,400,240,(u32)(255*clampf(fade,0,1)));else solid(0,0,400,240,(u32)(255*clampf(fade,0,1)));}
 if(!pen)return;
 GSPGPU_FlushDataCache(digits,pen*sizeof(V));streams(digits);
 C3D_Mtx m;Mtx_OrthoTilt(&m,0,400,240,0,-1,1,true);matrix(&m);
 C3D_DepthTest(false,GPU_ALWAYS,GPU_WRITE_COLOR);C3D_TexBind(0,fresh?&menuAtlas:&atlas);C3D_DrawArrays(GPU_TRIANGLES,0,pen);
 if(screen==4&&level>10){
  int start=pen;headline(200,15,20,world,WHITE);textline(200,43,11,name,WHITE);
  GSPGPU_FlushDataCache(digits+start,(pen-start)*sizeof(V));C3D_TexBind(0,&atlas);C3D_DrawArrays(GPU_TRIANGLES,start,pen-start);
 }
}
static s16 *tracks[2];static u16 *indices[2];
static V *animated[2];
static float elapsedAnim;static int lastClip=-1;
#include "players.h"
static s16 *routeData;
static s16 *actionPose(int id,int frame,int n){
 static s16 *cache;static int prev=-1;
 if(!cache)cache=malloc(15234*6*12);
 if(!cache)return NULL;
 int slot=id+12*cat;
 if(slot!=prev){
  FILE *f=fopen("romfs:/actions6.bin","rb");if(!f)return NULL;
  bool ok=!fseek(f,((cat?14394*144:0)+id*n*12)*6,SEEK_SET)&&fread(cache,n*6,12,f)==12;
  fclose(f);prev=ok?slot:-1;if(!ok)return NULL;
 }
 return cache+n*3*frame;
}
static void animate(float dt){
 int action=screen==7?(lostTime<2?3:lostTime<5?4:5):hurtTime>0?2:trunk>=0?0:releaseTree>0&&level&&!grounded?1:-1;
 static bool wasGround,wasBoost;static float lastSpeed,transitionAge;
 static int transition=-1;static int oldLevel=-1;
 bool boost=dash>=.6f;
 if(oldLevel!=level||age<.08f){transition=-1;oldLevel=level;wasGround=grounded;lastSpeed=runSpeed;}
 if(grounded&&!wasGround&&!roll&&!pound){transition=6;transitionAge=0;}
 else if(grounded&&boost&&!wasBoost){transition=7;transitionAge=0;}
 else if(grounded&&lastSpeed>400&&runSpeed<=400&&!roll){transition=8;transitionAge=0;}
 wasBoost=boost;wasGround=grounded;lastSpeed=runSpeed;
 if(!grounded||transitionAge>(transition==6?.115f:.16f))transition=-1;
 if(action<0&&pipeIn<=0&&pipeExit<=0&&ride<0&&!swimming&&screen==2){
  if(level==5&&riverState==1)action=riverClip==3?10:riverClip==4?11:9;
  else if(attack<=0&&!climbing)action=transition;
 }
 transitionAge+=dt;
 if(hero&&hurtTime>0&&((int)(hurtTime*20)&1))return;
 if(!hero&&(action>=0||swimming||pipeIn>0||ride>=0||pipeExit>0)&&routeData){
  int n=cat?15234:14394;
  int frame=pipeIn>0?(int)fminf(11,(.25f-pipeIn)*48):ride<0?24+(int)fminf(11,60*(.2f-pipeExit)):pipeAge<.16f?(int)(pipeAge*75):12+(int)(pipeAge*24)%12;
  const s16 *pos=routeData+3*((cat?14394*36:0)+n*frame);
  if(swimming){int phase=(runSpeed<50?12:0)+(int)(clockGame*14)%12;pos=routeData+3555360+3*((cat?14394*24:0)+n*phase);}
  if(action>=0){
   float phase=action==0?clockGame*16:action==1?(.35f-releaseTree)*34:action==2?(.45f-hurtTime)*26:action==3?lostTime*6:lostTime*12;
   if(action>=9)phase=clockGame*13;
   else if(action>=6)phase=fminf(11,transitionAge*(action==6?96:72));
   const s16 *pickPose=actionPose(action,(int)fmaxf(0,phase)%12,n);if(pickPose)pos=pickPose;
  }
  V *v=animated[frameID];memcpy(v,(V*)(routeData+3199824)+(cat?14394:0),sizeof(V)*n);
  for(int i=0;i<n;i++){v[i].x=pos[3*i]*.125f;v[i].y=pos[3*i+1]*.125f;v[i].z=pos[3*i+2]*.125f;}
  GSPGPU_FlushDataCache(v,n*sizeof(V));streams(v);
  C3D_Mtx mat=view;Mtx_Translate(&mat,x,y,z,true);Mtx_RotateY(&mat,yaw,true);
  if(ride>=0&&pipeAge>=.16f){Mtx_Translate(&mat,0,70,0,true);Mtx_RotateX(&mat,pipeTilt-1.57079633f,true);}
  float actionSize=1.12f*growth();Mtx_Scale(&mat,actionSize,actionSize,actionSize);
  matrix(&mat);int cursor=0;const int counts[]={2556,7491,2388,1806,153,1806,153,9783,2904,588};
  for(int i=cat?5:0;i<(cat?10:5);i++){Batch q=batch[i];q.first=cursor;q.num=counts[i];cursor+=q.num;draw(&q);}
  return;
 }
 int suit=cat?1:0;
 int clip=climbing&&cat?4:attack>0&&cat?(grounded?3:5):!grounded?2:runSpeed>680?(cat?6:4):runSpeed>20?(runSpeed<380&&!cat?3:1):0;
 int extra=cat?7:5;
 if(level>0&&!climbing&&attack<=0){
  if(pound)clip=extra+1;
  else if(roll>0)clip=extra+4;
  else if(longJump)clip=extra+5;
  else if(crouching)clip=extra+(runSpeed>25?3:2);
  else if(!grounded&&speedY<0)clip=extra;
 }
 if(screen==3)clip=extra+6+(finish<.85f?0:finish<1.35f?1:2);
 static int oldHero=-1,oldSuit=-1,previous=-1,prevFrame;
 if(oldHero!=hero||oldSuit!=suit){previous=lastClip=-1;oldHero=hero;oldSuit=suit;}
 if(clip!=lastClip){previous=lastClip;lastClip=clip;elapsedAnim=0;}else elapsedAnim+=dt;
 float phase=elapsedAnim*(clip==0?.32f:clip==2?1.4f:clip==3&&cat?3.f:clip==5?2.5f:fmaxf(.86f,runSpeed/460));
 if(screen==3)phase=elapsedAnim*(finish<.85f?1.3f:finish<1.35f?2.f:.56f);
 bool once=screen==3||clip==2||(clip==3&&cat)||(clip==5&&cat)||clip==extra||clip==extra+1||clip==extra+5;
 float sample=(once?fminf(.9375f,phase):phase-floorf(phase))*16;
 int a=(int)sample,b=(a+1)%16;float alpha=sample-a;
 int total=rigCounts[hero][suit];
 int num=hero?vertexCount[suit]:(suit?LEN_indices1:LEN_indices0)/2;
 const s16 *first=tracks[suit]+(clip*16+a)*total*3,*second=tracks[suit]+(clip*16+b)*total*3;
 const s16 *prior=previous>=0&&elapsedAnim<.1f?tracks[suit]+(previous*16+prevFrame)*total*3:NULL;
 if(!prior)prevFrame=a;
 float blend=elapsedAnim*10;
 blend=blend*blend*(3-2*blend);
 int start=batch[ranges[suit*3][0]].first;
 V *dst=animated[frameID];memcpy(dst,hero?custom[suit]:verts+start,num*sizeof(V));
 for(int i=0;i<num;i++){
  int j=3*indices[suit][i];
  dst[i].x=(first[j]+alpha*(second[j]-first[j]))*.125f;
  dst[i].y=(first[j+1]+alpha*(second[j+1]-first[j+1]))*.125f;
  dst[i].z=(first[j+2]+alpha*(second[j+2]-first[j+2]))*.125f;
  if(prior){
   dst[i].x+=(1-blend)*(prior[j]*.125f-dst[i].x);
   dst[i].y+=(1-blend)*(prior[j+1]*.125f-dst[i].y);
   dst[i].z+=(1-blend)*(prior[j+2]*.125f-dst[i].z);
  }
 }
 GSPGPU_FlushDataCache(dst,num*sizeof(V));streams(dst);
 C3D_Mtx mat=view;Mtx_Translate(&mat,x,y+2,z,true);Mtx_RotateY(&mat,yaw,true);
 float size=1.12f*growth();Mtx_Scale(&mat,size,size,size);matrix(&mat);
 if(hero){for(int i=0;i<pieceCount[suit];i++)draw(&pieces[suit][i]);return;}
 for(int i=ranges[suit*3][0];i<ranges[suit*3][1];i++){Batch q=batch[i];q.first-=start;draw(&q);}
}
