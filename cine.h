typedef struct {u32 index;u8 rgba[4];float u,v;} KeyV;
typedef struct {
 int frames,n,nt,points,runs,indices,vertices,moving;
} CineHeader;
static CineHeader ch;
static struct {
 FILE *f;
 int part,loaded,base,groups[128][3];
 float camera[520][11],time;
 C3D_Tex tx[96];
 KeyV *src;V *vb[2];u16 *idx;s16 *keys,*next;
} cine;
static void closeCine(void){
 C3D_FrameSync();
 if(cine.f)fclose(cine.f);
 for(int i=0;i<96;i++)if(cine.tx[i].data)C3D_TexDelete(cine.tx+i);
 if(cine.idx)linearFree(cine.idx);
 for(int i=0;i<2;i++)if(cine.vb[i])linearFree(cine.vb[i]);
 free(cine.src);free(cine.keys);free(cine.next);memset(&cine,0,sizeof cine);
}
static void scoreCine(int i){
 if(!sound)return;
 ndspChnWaveBufClear(0);ndspChnReset(0);current=-1;
 FILE *f=fopen(i==2?"romfs:/score2.pcm":i?"romfs:/score1.pcm":"romfs:/score0.pcm","rb");if(!f)return;
 size_t bytes=fread(pcm,1,LEN_Field01,f);fclose(f);if(!bytes)return;
 DSP_FlushDataCache(pcm,bytes);ndspChnSetRate(0,14000);ndspChnSetFormat(0,NDSP_FORMAT_MONO_PCM16);
 float mix[12]={.52f,.52f};ndspChnSetMix(0,mix);
 memset(&wave,0,sizeof wave);wave.data_vaddr=pcm;wave.nsamples=bytes/2;ndspChnWaveBufAdd(0,&wave);
}
static bool openCine(int part){
 closeCine();char path[48];snprintf(path,sizeof path,"romfs:/scene%d.bin",part);
 FILE *f=cine.f=fopen(path,"rb");if(!f)return false;
 cine.part=part;cine.loaded=-1;
 if(fread(&ch,sizeof ch,1,f)!=1||ch.nt<1||ch.nt>96||ch.runs<1||ch.runs>128||ch.n<2||ch.n>520||ch.vertices<1||ch.vertices>65535||ch.indices<1||ch.indices>250000||ch.points>50000||ch.moving<1||ch.moving>ch.points||ch.frames<1)goto fail;
 if(fread(cine.camera,44,ch.n,f)!=ch.n||fread(cine.groups,12,ch.runs,f)!=ch.runs)goto fail;
 for(int i=0;i<ch.nt;i++){
  C3D_Tex *t=cine.tx+i;
  if(!C3D_TexInit(t,64,64,GPU_RGB565)||fread(t->data,1,8192,f)!=8192)goto fail;
  C3D_TexSetWrap(t,GPU_REPEAT,GPU_REPEAT);C3D_TexSetFilter(t,GPU_LINEAR,GPU_LINEAR);C3D_TexFlush(t);
 }
 cine.src=malloc(ch.vertices*sizeof(KeyV));cine.idx=linearAlloc(2*ch.indices);
 cine.keys=malloc(ch.points*6);cine.next=malloc(ch.moving*6);
 if(!cine.src||!cine.idx||!cine.keys||!cine.next)goto fail;
 if(fread(cine.src,sizeof(KeyV),ch.vertices,f)!=ch.vertices||fread(cine.idx,2,ch.indices,f)!=ch.indices)goto fail;
 GSPGPU_FlushDataCache(cine.idx,2*ch.indices);
 int fixed=ch.points-ch.moving;
 if(fread(cine.keys,6,fixed,f)!=fixed)goto fail;
 cine.base=ftell(f);
 for(int k=0;k<2;k++){
  V *v=cine.vb[k]=linearAlloc(ch.vertices*sizeof(V));if(!v)goto fail;
  for(int i=0;i<ch.vertices;i++){
   KeyV a=cine.src[i];if(a.index>=ch.points)goto fail;
   memcpy(v[i].color,a.rgba,4);v[i].u=a.u;v[i].v=a.v;
   if(a.index<fixed){s16 *p=cine.keys+3*a.index;v[i].x=p[0]*.5f;v[i].y=p[1]*.5f;v[i].z=p[2]*.5f;}
  }
 }
 if(!part||part==2||part==4)scoreCine(part/2);
 return true;
 fail:closeCine();return false;
}
static void drawCine(void){
 float key=fminf(ch.n-1.001f,cine.time*60*(ch.n-1)/ch.frames);
 int frame=(int)key,fixed=ch.points-ch.moving;float f=key-frame;
 if(cine.loaded!=frame){
  s16 *a=cine.keys+3*fixed;
  if(cine.loaded>=0&&frame==cine.loaded+1)memcpy(a,cine.next,ch.moving*6);
  else if(fseek(cine.f,cine.base+frame*ch.moving*6,SEEK_SET)||fread(a,6,ch.moving,cine.f)!=ch.moving){cine.time=999;return;}
  if(fread(cine.next,6,ch.moving,cine.f)!=ch.moving){cine.time=999;return;}
  cine.loaded=frame;
 }
 V *v=cine.vb[frameID];
 for(int i=0;i<ch.vertices;i++){
  int id=cine.src[i].index;if(id<fixed)continue;
  s16 *a=cine.keys+3*id,*b=cine.next+3*(id-fixed);
  v[i].x=.5f*(a[0]+f*(b[0]-a[0]));v[i].y=.5f*(a[1]+f*(b[1]-a[1]));v[i].z=.5f*(a[2]+f*(b[2]-a[2]));
 }
 float p[11];for(int j=0;j<11;j++)p[j]=cine.camera[frame][j]*(1-f)+cine.camera[frame+1][j]*f;
 C3D_Mtx projection,cam,result;Mtx_PerspTilt(&projection,p[3],400.f/240,6,52000,false);
 Mtx_LookAt(&cam,FVec3_New(p[4],p[5],p[6]),FVec3_New(p[7],p[8],p[9]),FVec3_New(0,1,0),false);
 Mtx_Multiply(&result,&projection,&cam);matrix(&result);streams(v);
 GSPGPU_FlushDataCache(v,ch.vertices*sizeof(V));
 if(cine.part==3){
  streams(verts);bound=-1;C3D_DepthTest(true,GPU_GEQUAL,GPU_WRITE_ALL);
  for(int i=STATIC_START;i<NB;i++)if(batch[i].num&&batch[i].level==0)draw(batch+i);
  streams(coast);C3D_TexBind(0,&textures[NT+48+9]);C3D_DrawArrays(GPU_TRIANGLES,SEA_FIRST,SEA_COUNT);
  streams(v);
 }
 int offset=0;
 for(int j=0;j<ch.runs;j++){
  int *g=cine.groups[j];if(g[1]<0||g[1]>=ch.nt||g[2]<0||offset+g[2]>ch.indices)break;
  C3D_DepthTest(true,GPU_GEQUAL,g[0]?GPU_WRITE_COLOR:GPU_WRITE_ALL);
  C3D_TexBind(0,cine.tx+g[1]);C3D_DrawElements(GPU_TRIANGLES,g[2],C3D_UNSIGNED_SHORT,cine.idx+offset);
  offset+=g[2];
 }
 bound=-1;
}
