#include "menu5.h"
static C3D_Tex menuAtlas;
static const Sprite5 *const portrait5[]={&uiFace0,&uiFace1,&uiFace2,&uiFace3,&uiFace4};
static const Sprite5 *const badge5[]={&uiBadge0,&uiBadge1,&uiBadge2,&uiBadge3,&uiBadge4};
static const Sprite5 *const title5[]={&uiTitle0,&uiTitle1,&uiTitle2,&uiTitle3,&uiTitle4,&uiTitle5,&uiTitle6,&uiTitle7,&uiTitle8,&uiTitle9,&uiTitle10};
static const Sprite5 *const course5[]={0,&uiCourse0,&uiCourse1,0,&uiCourse2,&uiCourse3,&uiCourse4,&uiCourse5,&uiCourse6,&uiCourse7,&uiCourse8};
static bool menuLoad(void){
 FILE *f=fopen("romfs:/menu5.bin","rb");if(!f)return false;
 bool ok=C3D_TexInit(&menuAtlas,1024,1024,GPU_RGBA4)&&fread(menuAtlas.data,1,2097152,f)==2097152;
 fclose(f);if(!ok)return false;
 C3D_TexSetFilter(&menuAtlas,GPU_LINEAR,GPU_LINEAR);C3D_TexFlush(&menuAtlas);return true;
}
static void layer(const Sprite5 *s,float x,float y,float w,float h,u32 col){
 int start=pen;if(start>2394)return;
 rect(roundf(x),roundf(y),roundf(w),roundf(h),s->x,s->y,s->w,s->h,col);
 for(int i=start;i<pen;i++)digits[i].u*=.5f;
}
static void stamp5(const Sprite5 *s,int x,int y){layer(s,x,y,s->w,s->h,WHITE);}
static void middle5(const Sprite5 *s,float x,float y,float h){float w=h*s->w/s->h;layer(s,x-w/2,y-h/2,w,h,WHITE);}
static void block5(int x,int y,int w,int h,u32 c){
 int start=pen;solid(x,y,w,h,c);for(int i=start;i<pen;i++){digits[i].u=(uiPlain.x+3)/1024.f;digits[i].v=1-(uiPlain.y+3)/1024.f;}
}
static void teeth5(int y,int dir,int count,u32 col){
 for(int i=0;i<count&&pen<2396;i++){
  float a=i*400.f/count,b=(i+1)*400.f/count;
  for(int k=0;k<3;k++)digits[pen++]=(V){k==0?a:k==1?(a+b)/2:b,y+(k==1?dir*3:0),0,{col>>24,col>>16,col>>8,col},(uiPlain.x+2)/1024.f,1-(uiPlain.y+2)/1024.f};
 }
}
static void figures(int x,int y,int amount,int height){
 static const Sprite5 *const glyph[]={&uiDigit0,&uiDigit1,&uiDigit2,&uiDigit3,&uiDigit4,&uiDigit5,&uiDigit6,&uiDigit7,&uiDigit8,&uiDigit9};
 amount=amount<0?0:amount>999?999:amount;
 int d=amount>=100?100:amount>=10?10:1;
 for(;d;d/=10){middle5(glyph[amount/d%10],x,y,height);x+=height*.84f;}
}
static int greenTotal(int f){
 int total=0;for(int j=1;j<=10;j++)if(bestStars[f][j]>0&&bestStars[f][j]<=5)total+=bestStars[f][j];return total;
}
static void playerBar(void){
 int h=hero>=0&&hero<5?hero:0;
 stamp5(badge5[h],40,216);
 middle5(portrait5[h],62,219+1.6f*sinf(menuAge*4),31);
 float t=fmodf(menuAge,3.f);
 if(t<.7f)layer(&uiHighlight,40+65*t,216,31,13,0xffffff6a);
}
static void drawFiles(int frame){
 static const Sprite5 *const cards[]={&uiCard0,&uiCard1,&uiCard2};
 stamp5(&uiFileBase,0,0);teeth5(27,1,39,0xcd0808ff);
 for(int i=0;i<3;i++){
  float f=slot==i?1:0;
  float x=77+123*i+.3125f*(i==0?fileMove1:i==1?fileMove2:fileMove3)[frame];
  float y=107+fileDrop*4;
  layer(cards[i],x-62-3*f,y-60-3*f,124+6*f,120+6*f,WHITE);
  if(cleared[i]){
   middle5(&uiTitle0,x,y-2,21);
   middle5(portrait5[fileHero[i]],x-31,y+27,26);
   middle5(&uiGreen,x,y+26,23);middle5(&uiStamp,x+30,y+26,24);
   figures(x-36,y+40,fileLives[i],10);figures(x-5,y+40,greenTotal(i),10);figures(x+29,y+40,0,10);
  }else middle5(&uiNew,x,y-1,19);
  if(i==slot){
   float a=62+1.3f*sinf(menuAge*5);
   for(int u=-1;u<=1;u+=2)for(int v=-1;v<=1;v+=2)layer(&uiCursor,x+a*u,y+(a-2)*v,-u*17,-v*17,WHITE);
  }
 }
 if(fileMode){
  block5(59,172,282,31,0xfffffff8);
  const Sprite5 *t=fileMode==1?&uiPrompt0:fileMode==2?&uiPrompt1:&uiPrompt3;
  middle5(t,200,179,12);middle5(&uiPrompt2,200,195,10);
 }
}
static void drawRoster(void){
 static const Sprite5 *const lanes[]={&uiLane0,&uiLane1,&uiLane2,&uiLane3,&uiLane4,&uiLane5};
 static const Sprite5 *const pads[]={&uiPad0,&uiPad1,&uiPad2,&uiPad3};
 stamp5(&uiCastBase,0,0);teeth5(27,1,39,0xcd0808ff);
 int group[]={0,2,1,3};
 for(int i=0;i<4;i++){
  int who=previewParty?group[i]:i?5:pick;
  float y=36+205*(1-clampf((menuAge-i*.033f)*5,0,1));
  stamp5(lanes[who],40+i*80,y);
  if(who==5)layer(&uiPad4,63+i*80,y+8,34,10,0xffffff8f);
  else stamp5(pads[i],63+i*80,y+8);
 }
}
static void drawPause(void){
 block5(0,0,400,240,0xffffffc8);block5(0,0,400,60,0xbd1004ff);
 block5(0,204,400,36,0xb90907ff);teeth5(60,1,60,0xbd1004ff);teeth5(204,-1,60,0xb90907ff);
 if(level>=0&&level<=10){
  middle5(title5[level],200,level?29:30,level==7?22:33);
  if(course5[level])middle5(course5[level],200,52,8);
 }
 for(int i=0;i<2;i++){
  float f=clampf(menuAge*8,.1f,1)*(choice==i?1.025f:.985f);
  middle5(!i?&uiPause0:level?&uiPause1:&uiPause2,200,103+i*59,52*f);
 }
 block5(346,64,54,135,0xffffff98);
 middle5(&uiSide0,373,87,33);middle5(&uiSide1,373,172,37);
 playerBar();
}
static void drawWorld(void){
 middle5(&uiTitle0,81,26,29);
 middle5(portrait5[hero],25,108,23);figures(40,115,lives,11);
 middle5(&uiGreen,25,134,18);figures(40,138,greenTotal(slot),11);
 middle5(&uiStamp,25,155,17);figures(40,158,0,11);
 middle5(&uiCoin,25,176,15);figures(40,178,fileCoins[slot],11);
 stamp5(&uiShortcut0,322,168);stamp5(&uiShortcut1,322,186);
 playerBar();
}
