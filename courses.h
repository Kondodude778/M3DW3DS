#ifdef COURSE_TEST
#include "catalog.h"
#ifdef CAMPAIGN
#define SAVEFILE "sdmc:/3DW-Native-v1.sav"
#else
#define SAVEFILE "sdmc:/3DW-Native-test.sav"
#endif
#else
#define SAVEFILE "sdmc:/3DW-Native-v1.sav"
#endif
static const Point nodes[12]={
 {0},{-2350,0,200},{-1700,0,200},{0},{-200,0,200},{450,0,-650},{600,0,450},{2000,200,-1050},{-1000,0,550},{1375,0,550},{-1100,50,-400},{-1500,0,950}
};
static const Point spawn[11]={
 {0},{-4730,1830,7800},{35600,600,-350},{0},{550,-2650,4700},{50,1000,19100},{1550,1050,5500},{34800,1250,-12300},{11300,600,600},{900,-250,1050},{-100,0,0}
};
static bool courseData(int l){
 static int active;
 int want=l>3?l:0;
 if(want==active)return true;
 const int start=265569,firstTexture=120;
 int n=LEN_vertices/sizeof(V)-start,nb=NB-STATIC_START,no=NO,nt=LEN_textures/32768-firstTexture;
 FILE *f=pack;
 if(want){
#ifdef HOST_TEST
  f=fopen("Native/courses.bin","rb");
#else
  f=fopen("romfs:/courses.bin","rb");
#endif
#ifdef COURSE_TEST
  if(l>10){
   if(f)fclose(f);
   if(catalog[cursor].id!=l)return false;
#ifdef HOST_TEST
   f=fopen("Native/catalog.bin","rb");
#else
   f=fopen("romfs:/catalog.bin","rb");
#endif
   if(f&&fseek(f,catalog[cursor].offset,SEEK_SET)){fclose(f);return false;}
  }
#endif
  if(!f)return false;
  int a[5];
  while(1){
   if(fread(a,sizeof a,1,f)!=1||a[1]<1||a[1]>n||a[2]<1||a[2]>nb||a[3]<0||a[3]>no||a[4]<0||a[4]>nt){fclose(f);return false;}
   if(a[0]==l)break;
   if(fseek(f,a[1]*sizeof(V)+a[2]*sizeof(Batch)+a[3]*sizeof(Obj)+a[4]*32768,SEEK_CUR)){fclose(f);return false;}
  }
  n=a[1];nb=a[2];no=a[3];nt=a[4];
 }
#ifndef HOST_TEST
 C3D_FrameSync();
#endif
 memset(batch+STATIC_START,0,(NB-STATIC_START)*sizeof(Batch));
 memset(initial,0xff,sizeof initial);
 bool ok;
 if(want){
  ok=fread(verts+start,sizeof(V),n,f)==n&&fread(batch+STATIC_START,sizeof(Batch),nb,f)==nb&&fread(initial,sizeof(Obj),no,f)==no;
 }else{
  ok=asset(verts+start,OFF_vertices+start*sizeof(V),n*sizeof(V))&&asset(batch,OFF_batches,LEN_batches)&&asset(initial,OFF_objects,LEN_objects)&&!fseek(pack,OFF_textures+firstTexture*32768,SEEK_SET);
 }
#ifndef HOST_TEST
 GSPGPU_FlushDataCache(verts+start,n*sizeof(V));
 for(int i=firstTexture;ok&&i<firstTexture+nt;i++){
  ok=fread(textures[i].data,1,32768,f)==32768;
  C3D_TexFlush(&textures[i]);
 }
#endif
 if(want)fclose(f);
 active=ok?want:-1;
 return ok;
}
