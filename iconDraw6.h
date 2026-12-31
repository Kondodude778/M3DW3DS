#include "icon6.h"
static bool drawIcon6(int kind){
 static short *keys;
 static V *scratch[2];static int used[2];static int prev=-1;
 if(level||kind>=32||kind<0||!icon6[kind].num)return false;
 if(!keys){
  FILE *fp=fopen("romfs:/icon6.bin","rb");if(!fp)return false;
  keys=malloc(ICON6_BYTES);
  if(!keys||fread(keys,1,ICON6_BYTES,fp)!=ICON6_BYTES){free(keys);keys=NULL;}
  fclose(fp);if(!keys)return false;
 }
 if(prev!=frameID){prev=frameID;used[prev]=0;}
 if(!scratch[prev])scratch[prev]=linearAlloc(54000*sizeof(V));
 int n=icon6[kind].num,first=icon6[kind].first;
 if(!scratch[prev]||n+used[prev]>54000)return false;
 V *v=scratch[prev]+used[prev];used[prev]+=n;memcpy(v,verts+first,n*sizeof(V));
 float t=fmodf(clockGame*720/icon6[kind].period,12);int k=t;float w=t-k;
 short *base=keys+3*icon6[kind].offset,*a=base+k*n*3,*b=base+((k+1)%12)*n*3;
 for(int i=0;i<n;i++){
  int j=3*i;
  v[i].x=(a[j]+w*(b[j]-a[j]))*.125f;
  v[i].y=(a[j+1]+w*(b[j+1]-a[j+1]))*.125f;
  v[i].z=(a[j+2]+w*(b[j+2]-a[j+2]))*.125f;
 }
 GSPGPU_FlushDataCache(v,n*sizeof(V));streams(v);
 for(int i=ranges[kind*3][0];i<ranges[kind*3][1];i++){Batch q=batch[i];q.first-=first;draw(&q);}
 streams(verts);return true;
}
static void drawBridge6(void){
 static V *v;static C3D_Tex materials[2];
 const int n=(876+4067)*3;
 if(!v){
  FILE *f=fopen("romfs:/bridge6.bin","rb");if(!f)return;
  v=linearAlloc(n*sizeof(V));
  if(!v||fread(v,sizeof(V),n,f)!=n){if(v)linearFree(v);v=NULL;}
  for(int i=0;v&&i<2;i++){
   C3D_Tex *t=&materials[i];
   if(!C3D_TexInit(t,128,128,GPU_RGB565)||fread(t->data,1,32768,f)!=32768){
    for(int k=0;k<=i;k++)if(materials[k].data)C3D_TexDelete(&materials[k]);
    linearFree(v);v=NULL;break;
   }
   C3D_TexSetWrap(t,GPU_REPEAT,GPU_REPEAT);C3D_TexSetFilter(t,GPU_LINEAR,GPU_LINEAR);C3D_TexFlush(t);
  }
  fclose(f);if(!v)return;GSPGPU_FlushDataCache(v,n*sizeof(V));
 }
 streams(v);matrix(&view);bound=-1;
 C3D_TexBind(0,&materials[0]);C3D_DrawArrays(GPU_TRIANGLES,0,876*3);
 C3D_TexBind(0,&materials[1]);C3D_DrawArrays(GPU_TRIANGLES,876*3,4067*3);
}
