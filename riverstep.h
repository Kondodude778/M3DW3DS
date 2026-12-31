#include "river6.h"
#include "channel6.h"
static int riverClip,riverState;
static float surge,riverClock,riverY;
static void resetRiver(void){riverState=riverClip=0;surge=riverClock=0;riverY=1000;}
static bool riverStep(float dt,u32 down,circlePosition pad){
 if(level!=5)return false;
 if(riverState==2){
  if(distance2(-2331.64f,-209400)<350*350){
   pipeTo=(Point){42900,-35880,-284300};pipeIn=.25f;riverState=3;effect(17);
  }
  return false;
 }
 if(riverState==3)return false;
 if(!riverState){
  if(distance2(50,17600)>460*460)return false;
  riverState=1;z=17600;y=1220;x=50;speedY=0;grounded=true;
 }
 surge=fmaxf(0,surge-dt);
 for(unsigned i=0;i<sizeof boosts6/sizeof *boosts6;i++)
  if(distance2(boosts6[i].x,boosts6[i].z)<285*285&&fabsf(y-boosts6[i].y)<650){if(!surge)effect(4);surge=.85f;}
 float steer=fmaxf(-1,fminf(1,pad.dx/145.f));
 vx+=(steer*2150-vx)*fminf(1,dt*6);
 vz+=((-2750-6*pad.dy-(surge>0?1550:0))-vz)*fminf(1,dt*3);
 z+=vz*dt;x+=vx*dt;
 float t=fmaxf(0,fminf(883.99f,(14000-z)/250));int j=(int)t;
 Point a=channel6[j],b=channel6[j+1];
 float mid=(a.x+a.z)*.5f,width=fmaxf(100,(a.z-a.x)*.5f-180);
 x=fminf(mid+width,fmaxf(mid-width,x));
 float base=a.y+(b.y-a.y)*(t-j);
 if(grounded&&(down&(KEY_A|KEY_B))){speedY=1980;grounded=false;effect(0);}
 speedY-=4200*dt;riverY+=dt*speedY;
 int clip=z>14000?1:steer<-.32f?3:steer>.32f?4:2;
 if(riverY<=base){
  if(!grounded&&speedY<-1000){effect(23);clip=7;}
  riverY=base;speedY=0;grounded=true;
 }else if(riverY>base+20||!grounded){grounded=false;clip=speedY>0?5:6;}
 if(riverClip==7&&riverClock<.22f&&grounded)clip=7;
 riverClock=clip==riverClip?riverClock+dt:0;riverClip=clip;
 y=riverY+220;yaw=atan2f(vx,vz);runSpeed=air=0;
 for(int i=0;i<NO;i++)if(!dead[i]&&obj[i].level==5&&(obj[i].type==2||obj[i].type==3)&&distance2(obj[i].x,obj[i].z)<300*300&&fabsf(y-obj[i].y)<500){
  dead[i]=true;if(obj[i].type==2)coins++;else stars++;effect(4);
 }
 if(z<-206900){warp((Point){-2325,-38950,-207450});riverState=2;}
 return true;
}
