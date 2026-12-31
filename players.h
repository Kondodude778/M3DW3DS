#include "roster.h"
static V *custom[2];
static Batch pieces[2][18];
static int pieceCount[2],vertexCount[2];
static bool setPlayer(int id){
 if(id==hero)return true;
 C3D_FrameSync();
 if(!id){
  for(int i=0;i<2;i++)if(!asset(tracks[i],i?OFF_anim1:OFF_anim0,i?LEN_anim1:LEN_anim0)||!asset(indices[i],i?OFF_indices1:OFF_indices0,i?LEN_indices1:LEN_indices0))return false;
  hero=0;return true;
 }
 FILE *f=fopen("romfs:/players.bin","rb");if(!f)return false;
 for(int i=0;i<2;i++){
  int n=rigCounts[id][i];int bytes=n*6*16*(i?16:14);
  const int *meta=blocks[(id-1)*2+i];
  int count=meta[1]/2,parts,stored;
  if(bytes!=meta[3]||count>14892||fseek(f,meta[2]+bytes,SEEK_SET)||fread(&stored,4,1,f)!=1||stored!=count||fread(&parts,4,1,f)!=1||parts<1||parts>18)goto error;
  long start=meta[0];
  vertexCount[i]=count;pieceCount[i]=parts;
  int first=0;
  for(int k=0;k<parts;k++){
   int t,m;
   if(fread(&t,4,1,f)!=1||fread(&m,4,1,f)!=1||t<0||t>=NT+12||m<1||m>count-first)goto error;
   pieces[i][k]=(Batch){.first=first,.num=m,.tex=t};first+=m;
  }
  if(!custom[i])custom[i]=malloc(16000*sizeof(V));
  if(!custom[i]||first!=count||fread(custom[i],sizeof(V),count,f)!=count)goto error;
  long after=ftell(f);
  if(fseek(f,start,SEEK_SET)||fread(indices[i],2,count,f)!=count||fseek(f,((start+2*count+31)&~31),SEEK_SET)||fread(tracks[i],1,bytes,f)!=bytes||fseek(f,after,SEEK_SET))goto error;
  for(int k=0;k<count;k++)if(indices[i][k]>=n)goto error;
 }
 int num;
 if(fread(&num,4,1,f)!=1||num<0||num>12)goto error;
 for(int i=0;i<num;i++){
  if(!textures[NT+i].data&&!C3D_TexInit(&textures[NT+i],128,128,GPU_RGB565))goto error;
  if(fread(textures[NT+i].data,1,32768,f)!=32768)goto error;
  C3D_TexSetWrap(&textures[NT+i],GPU_REPEAT,GPU_REPEAT);C3D_TexSetFilter(&textures[NT+i],GPU_LINEAR,GPU_LINEAR);C3D_TexFlush(&textures[NT+i]);
 }
 fclose(f);hero=id;return true;
 error:fclose(f);hero=-1;setPlayer(0);return false;
}
