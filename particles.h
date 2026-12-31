static void sky(void){
 C3D_Mtx m;Mtx_PerspTilt(&m,camFov*.017453293f,400.f/240,40,11400,false);
 Mtx_RotateX(&m,tilt,true);Mtx_RotateY(&m,azimuth,true);matrix(&m);
 C3D_DepthTest(false,GPU_ALWAYS,GPU_WRITE_COLOR);streams(details);bound=-1;
 C3D_FVUnifSet(GPU_VERTEX_SHADER,flowLoc,clockGame*.002f,0,0,0);
 for(int i=detailG[54][0];i<detailG[54][1];i++)draw(detailB+i);
 C3D_FVUnifSet(GPU_VERTEX_SHADER,flowLoc,0,0,0,0);
}
static void dust(float dt){
 static Point foot[32];static float life[32],delay;static int next;
 if(screen!=2||level==3||intro>0||ride>=0||age<.05f){memset(life,0,sizeof life);return;}
 static bool sprint;static float sparkDelay,lastHit;
 if(stompTime>lastHit){
  for(int i=0;i<8;i++){float a=.785398f*i;
   foot[i]=(Point){stompAt.x+58*cosf(a),stompAt.y,stompAt.z+58*sinf(a)};life[i]=.34f;
   foot[24+i]=foot[i];life[24+i]=.31f;
  }
 }
 lastHit=stompTime;sparkDelay-=dt;
 if(dt>0&&grounded&&dash>=.6f&&sparkDelay<=0){
  static int index;int i=24+(index++&7);
  foot[i]=(Point){x-65*sinf(yaw),y+24,z-65*cosf(yaw)};life[i]=.24f;sparkDelay=.045f;
 }
 if(dt>0&&grounded&&dash>=.6f&&!sprint){
  for(int i=0;i<8;i++){
   float angle=.785398f*i;
   foot[i]=(Point){x+65*cosf(angle)-50*sinf(yaw),y+12,z+65*sinf(angle)-50*cosf(yaw)};life[i]=.38f;
  }
  for(int i=24;i<32;i++){foot[i]=foot[i-24];life[i]=.30f;}
  next=8;delay=.025f;
 }
 sprint=dash>=.6f;
 if(dt>0&&splash>.38f)for(int i=0;i<10;i++){
  foot[i]=(Point){x+76*cosf(i*.6283f),surface,z+76*sinf(i*.6283f)};life[i]=.38f;
 }
 delay-=dt;
 if(dt>0&&delay<=0&&((grounded&&runSpeed>110)||swimming)){
  float side=next%2?10:-10;
  foot[next]=(Point){x-sinf(yaw)*48+side*cosf(yaw),y+19,z-cosf(yaw)*48-side*sinf(yaw)};
  life[next]=swimming?.38f:.32f;next=(next+1)%24;delay=swimming?.13f:sprint?.033f:runSpeed>600?.058f:.094f;
 }
 V *v=panel[frameID]+2800;int count=0;
 for(int i=0;i<32;i++){
  life[i]-=dt;if(life[i]<=0)continue;
  float a=life[i]/.38f,r=i>=24?14:(swimming?16:sprint?29:runSpeed>600?24:18)*fminf(1,a*2.7f)*(1+.12f*(i%3));
  if(i>=24){float angle=.785398f*(i-24);foot[i].x+=dt*430*cosf(angle);foot[i].z+=dt*430*sinf(angle);foot[i].y+=dt*(100+60*(i%4));}
  else if(swimming)foot[i].y+=dt*165;
  const int ix[]={0,1,2,0,2,3};
  for(int j=0;j<6;j++){
   int k=ix[j],u=k==1||k==2,b=k>=2;
   float h=(2*u-1)*r,t=(1-2*b)*r;
   v[count++]=(V){foot[i].x+cy*h+sy*sn*t,foot[i].y+24*(1-a)+cs*t,foot[i].z+sy*h-cy*sn*t,{255,255,255,(u8)(fminf(1,a*5)*255)},(uiPuff.x+2+(i%2)*128+u*124)/1024.f,1-(uiPuff.y+2+((i/2)%2)*128+b*124)/1024.f};
   if(i>=24){
    V *q=v+count-1;q->u=(uiPlain.x+3)/1024.f;q->v=1-(uiPlain.y+3)/1024.f;
    q->color[1]=218;q->color[2]=62;
    float dx=cosf(i*2.4f),dy=sinf(i*2.4f),aa=h*.24f*dx-t*dy,bb=h*.24f*dy+t*dx;
    q->x=foot[i].x+cy*aa+sy*sn*bb;q->y=foot[i].y+cs*bb;q->z=foot[i].z+sy*aa-cy*sn*bb;
   }
  }
 }
 if(!count)return;
 GSPGPU_FlushDataCache(v,count*sizeof(V));streams(v);matrix(&view);
 C3D_DepthTest(true,GPU_GEQUAL,GPU_WRITE_COLOR);C3D_TexBind(0,&menuAtlas);C3D_DrawArrays(GPU_TRIANGLES,0,count);
}
