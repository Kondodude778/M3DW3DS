// From EstebanPdN/CitroGX src/bounds.cpp, adapted to C. See CitroGX-LICENSE.txt.
enum { kOutside=0x40 };
static unsigned crossing(const float planes[6][4], const float* c, const float* e, unsigned active) {
    unsigned pending = 0;
    for (; active; active &= active - 1) {
        const unsigned i = __builtin_ctz(active);
        const float *p = planes[i];
        const float d = p[0] * c[0] + p[1] * c[1] + p[2] * c[2] + p[3];
        const float span = fabsf(p[0]) * e[0] + fabsf(p[1]) * e[1] + fabsf(p[2]) * e[2];
        if (d < -span) {
            return kOutside;
        }
        if (d < span) {
            pending |= 1u << i;
        }
    }
    return pending;
}


static float planes[6][4];
static void frustum(void){
 const float origins[]={centerX,camY,centerZ};
 const float right[]={cy,0,sy},up[]={sy*sn,cs,-cy*sn},forward[]={sy*cs,-sn,-cy*cs};
 for(int i=0;i<6;i++){
  float scale=i<2?width:i<4?width*.6f:i==4?1:-1;
  float d=camDist*scale+(i==4?-40:i==5?11400:0)+12;
  for(int j=0;j<3;j++){
   planes[i][j]=scale*forward[j]+(i<4?(i%2?-1:1)*(i<2?right[j]:up[j]):0);
   d-=planes[i][j]*origins[j];
  }
  planes[i][3]=d;
 }
}
static bool inView(float l,float b,float z0,float r,float t,float z1){
 const float c[]={(l+r)*.5f,(b+t)*.5f,(z0+z1)*.5f},e[]={(r-l)*.5f,(t-b)*.5f,(z1-z0)*.5f};
 return crossing(planes,c,e,63)!=kOutside;
}

