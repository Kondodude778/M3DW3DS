#include "terrain.h"
static const int *cellAt(float px,float pz){
 int key=level*1000000+(int)floorf(px/512)*1000+(int)floorf(pz/512);
 int a=0,b=sizeof cells/sizeof cells[0];
 while(a<b){int i=(a+b)/2;if(cells[i][0]==key)return cells[i];if(cells[i][0]<key)a=i+1;else b=i;}
 return NULL;
}
static float terrainAt(float px,float pz,float top,bool ceiling){
 const int *c=cellAt(px,pz);float best=ceiling?1e6f:-1e6f;
 if(!c)return best;
 for(int i=c[1];i<c[2];i++){
  const Surface *s=surfaces+ids[i];if((ceiling?-s->ny:s->ny)<.45f)continue;
  float ax=s->b-s->x,az=s->e-s->z,bx=s->f-s->x,bz=s->h-s->z;
  float det=ax*bz-az*bx,dx=px-s->x,dz=pz-s->z;
  if(fabsf(det)<.001f)continue;
  float m=(dx*bz-dz*bx)/det,n=(dz*ax-dx*az)/det;
  if(m<-.0001f||n<-.0001f||m+n>1.0001f)continue;
  float h=s->y+(s->d-s->y)*m+(s->g-s->y)*n;
  if(ceiling?(h>=top&&h<best):(h<=top&&h>best))best=h;
 }
 return best;
}
static bool walls(float *px,float *pz){
 const int *c=cellAt(*px,*pz);bool hit=false;
 if(c)for(int i=c[1];i<c[2];i++){
  const Surface *s=surfaces+ids[i];if(fabsf(s->ny)>=.45f)continue;
  float low=fminf(s->y,fminf(s->d,s->g)),high=fmaxf(s->y,fmaxf(s->d,s->g));
  if(high<=y+44||low>=y+132)continue;
  float cut=(fminf(high,y+132)+fmaxf(low,y+44))*.5f;
  Point p[3]={{s->x,s->y,s->z},{s->b,s->d,s->e},{s->f,s->g,s->h}},v[3];int n=0;
  for(int j=0;j<3;j++){
   Point a=p[j],b=p[(j+1)%3];if((a.y<cut)==(b.y<cut))continue;
   float t=(cut-a.y)/(b.y-a.y);v[n++]=(Point){a.x+t*(b.x-a.x),0,a.z+t*(b.z-a.z)};
  }
  if(n!=2)continue;
  float dx=v[1].x-v[0].x,dz=v[1].z-v[0].z;
  float k=fminf(1,fmaxf(0,((*px-v[0].x)*dx+(*pz-v[0].z)*dz)/(dx*dx+dz*dz+.001f)));
  float ex=*px-v[0].x-k*dx,ez=*pz-v[0].z-k*dz;
  float dist=ex*s->nx+ez*s->nz;
  if(dist>=39||dist< -18||ex*ex+ez*ez>39*39)continue;
  *px+=(39-dist)*s->nx;*pz+=(39-dist)*s->nz;hit=true;
 }
 for(int j=0;j<NO;j++){
  Obj o=obj[j];if(dead[j]||o.level!=level||!block(o.type)||o.y>=y+132||o.y+100<=y+44)continue;
  float dx=*px-o.x,dz=*pz-o.z;if(fabsf(dx)>=85||fabsf(dz)>=85)continue;
  if(fabsf(dx)>fabsf(dz))*px=o.x+copysignf(85,dx);else *pz=o.z+copysignf(85,dz);hit=true;
 }
 return hit;
}
