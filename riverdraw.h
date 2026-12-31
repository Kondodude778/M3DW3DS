static void riverDraw(bool surfacePass){
 static V *body[2],*water;static unsigned char *rgb;static short *poses;static bool ready;
 if(level!=5)return;
 if(!ready){
  FILE *f=fopen("romfs:/river6.bin","rb");if(!f)return;
  if(!body[0])body[0]=linearAlloc(sizeof(V)*RN6);
  if(!body[1])body[1]=linearAlloc(sizeof(V)*RN6);
  if(!water)water=linearAlloc(sizeof(V)*WN6*3);
  if(!rgb)rgb=malloc(3*RN6);
  if(!poses)poses=malloc(6*64*RN6);
  if(!body[0]||!body[1]||!water||!rgb||!poses||fread(rgb,3,RN6,f)!=RN6||fread(poses,6*RN6,64,f)!=64){fclose(f);return;}
  for(int i=0;i<WN6*3;i++){
   Point p;if(fread(&p,sizeof p,1,f)!=1){fclose(f);return;}
   water[i]=(V){p.x,p.y+5,p.z,{255,255,255,172},p.x/2300,p.z/2800};
  }
  fclose(f);GSPGPU_FlushDataCache(water,WN6*3*sizeof(V));ready=true;
 }
 if(surfacePass){
  streams(water);matrix(&view);C3D_TexBind(0,&textures[NT+48+9]);
  C3D_FVUnifSet(GPU_VERTEX_SHADER,flowLoc,clockGame*.03f,clockGame*.23f,0,0);
  C3D_DrawArrays(GPU_TRIANGLES,0,WN6*3);
  C3D_FVUnifSet(GPU_VERTEX_SHADER,flowLoc,0,0,0,0);return;
 }
 if(riverState>1)return;
 V *v=body[frameID];
 float t=riverState?riverClock:clockGame;
 float phase=(riverClip>=5?fminf(7,t*32):fmodf(t*13,8));
 int frame=(int)phase;float alpha=phase-frame;
 short *a=poses+(riverClip*8+frame)*RN6*3,*b=poses+(riverClip*8+(frame+1)%8)*RN6*3;
 for(int i=0;i<RN6;i++){
  int j=i*3;
  v[i]=(V){(a[j]+alpha*(b[j]-a[j]))*.125f,(a[j+1]+alpha*(b[j+1]-a[j+1]))*.125f,(a[j+2]+alpha*(b[j+2]-a[j+2]))*.125f,{rgb[j],rgb[j+1],rgb[j+2],255},0,0};
 }
 GSPGPU_FlushDataCache(v,RN6*sizeof(V));streams(v);
 C3D_Mtx m=view;Mtx_Translate(&m,riverState?x:50,riverY,riverState?z:17600,true);
 Mtx_RotateY(&m,riverState?yaw:3.141593f,true);matrix(&m);
 C3D_TexBind(0,&textures[0]);bound=0;C3D_DrawArrays(GPU_TRIANGLES,0,RN6);
}

