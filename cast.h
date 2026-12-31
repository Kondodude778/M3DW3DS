typedef struct {int count,num;Batch batches[16];V *buffer[2];s16 *movement;} Guest;
static Guest guests[3];
static bool castReady;
static bool loadCast(void){
 FILE *f=fopen("romfs:/cast.bin","rb");if(!f)return false;
 for(int i=0;i<3;i++){
  Guest *g=guests+i;
  if(fread(&g->count,4,1,f)!=1||fread(&g->num,4,1,f)!=1||g->count<1||g->count>12000||g->num<1||g->num>16)goto error;
  int start=0;
  for(int k=0;k<g->num;k++){
   int t,n;if(fread(&t,4,1,f)!=1||fread(&n,4,1,f)!=1||n<1||n>g->count-start)goto error;
   g->batches[k]=(Batch){.first=start,.num=n,.tex=t?t+12+i*12:0};start+=n;
  }
  g->buffer[0]=linearAlloc(g->count*sizeof(V));g->buffer[1]=linearAlloc(g->count*sizeof(V));
  g->movement=malloc(48*g->count);
  if(!g->buffer[0]||!g->buffer[1]||!g->movement||fread(g->buffer[0],sizeof(V),g->count,f)!=g->count||fread(g->movement,48,g->count,f)!=g->count)goto error;
  memcpy(g->buffer[1],g->buffer[0],g->count*sizeof(V));
  int num;if(fread(&num,4,1,f)!=1||num>12)goto error;
  for(int j=0;j<num;j++){
   C3D_Tex *t=&textures[NT+12+i*12+j];
   if(!C3D_TexInit(t,128,128,GPU_RGB565)||fread(t->data,1,32768,f)!=32768)goto error;
   C3D_TexSetWrap(t,GPU_REPEAT,GPU_REPEAT);C3D_TexSetFilter(t,GPU_LINEAR,GPU_LINEAR);C3D_TexFlush(t);
  }
 }
 fclose(f);return true;
 error:fclose(f);return false;
}
static void castDraw(void){
 if(level!=3||!castReady)return;
 for(int i=0;i<3;i++){
  Guest *g=guests+i;V *v=g->buffer[frameID];
  const s16 *p=g->movement+((int)(clockGame*13+i*3)%8)*g->count*3;
  for(int j=0;j<g->count;j++){v[j].x=p[3*j]*.125f;v[j].y=p[3*j+1]*.125f;v[j].z=p[3*j+2]*.125f;}
  float t=clockGame*.53f+i*.85f,px=2410+630*cosf(t),pz=2890+590*sinf(t);
  float py=floorAt(px,pz,150);if(py< -50)py=0;
  GSPGPU_FlushDataCache(v,g->count*sizeof(V));streams(v);
  C3D_Mtx m=view;Mtx_Translate(&m,px,py,pz,true);Mtx_RotateY(&m,-t,true);matrix(&m);
  for(int k=0;k<g->num;k++)draw(g->batches+k);
 }
}
