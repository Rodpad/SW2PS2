#include "cardicon.h"
#include <algorithm>
#include <cmath>
#include <limits>

bool CardIcon::load(const std::vector<uint8_t>& data) {
  if (data.size() < 20 || data.size() > 2 * 1024 * 1024) return false;
  auto word = [&](size_t i) { return uint32_t(data[i]) | uint32_t(data[i+1]) << 8 | uint32_t(data[i+2]) << 16 | uint32_t(data[i+3]) << 24; };
  const uint32_t shapes = word(4), vertices = word(16);
  if (!shapes || shapes > 64 || vertices < 3 || vertices > 30000 || uint64_t(vertices) * (uint64_t(shapes) * 8 + 16) > data.size() - 20) return false;
  if (!icon.load(data) || !icon.getVertexData() || !icon.getNormalUVData() || !icon.getColorData()) return false;
  const auto* v = icon.getVertexData();
  float lo[3] = {float(v[0].x), float(v[0].y), float(v[0].z)}, hi[3] = {lo[0], lo[1], lo[2]};
  for (uint32_t i = 1; i < vertices; ++i) {
    const float xyz[] = {float(v[i].x), float(v[i].y), float(v[i].z)};
    for (int k=0;k<3;++k) { lo[k]=std::min(lo[k],xyz[k]); hi[k]=std::max(hi[k],xyz[k]); }
  }
  cx=(lo[0]+hi[0])*0.5f; cy=(lo[1]+hi[1])*0.5f; cz=(lo[2]+hi[2])*0.5f;
  float span=std::max({hi[0]-lo[0],hi[1]-lo[1],hi[2]-lo[2]});
  if (span < 1) return false;
  scale = (SIZE * 0.75f) / span;
  return true;
}

bool CardIcon::render(double seconds, std::vector<uint32_t>& pixels) const {
  const uint32_t n = icon.getVertexCount(), shapes = icon.getAnimationShapes();
  if (n < 3 || !shapes) return false;
  std::vector<float> weights(shapes, 0);
  float duration = float(icon.getFrameLength()), speed = icon.getAnimSpeed();
  if (!std::isfinite(speed) || speed <= 0 || speed > 100) speed = 1;
  float t = duration > 0 ? std::fmod(float(seconds) * speed * 60.0f, duration) : 0;
  for (const auto& frame : icon.getFrames()) {
    if (frame.shapeId >= shapes) continue;
    float lt = -std::numeric_limits<float>::infinity(), nt = std::numeric_limits<float>::infinity();
    float lv = 0, nv = 0; bool haveLast = false, haveNext = false;
    auto key = [&](float kt, float value) {
      if (!std::isfinite(kt) || !std::isfinite(value)) return;
      float below = kt <= t ? kt : kt - duration, above = kt >= t ? kt : kt + duration;
      if (!haveLast || below > lt) { lt=below; lv=value; haveLast=true; }
      if (!haveNext || above < nt) { nt=above; nv=value; haveNext=true; }
    };
    for (const auto& k : frame.keys) key(k.time, k.value);
    if (frame.shapeId == 0) key(0, 1);
    if (haveLast && haveNext) { float p = nt > lt ? (t-lt)/(nt-lt) : 0; weights[frame.shapeId] = std::max(0.0f, lv+(nv-lv)*p); }
  }
  float total=0; for(float w:weights) total+=w;
  if (!(total > 0) || !std::isfinite(total)) { std::fill(weights.begin(),weights.end(),0); weights[0]=1; total=1; }
  for(float& w:weights) w/=total;
  struct V { float x,y,z,u,v,r,g,b,a; };
  std::vector<V> transformed(n);
  const auto* attrs=icon.getNormalUVData(); const auto* colors=icon.getColorData();
  const float angle=float(seconds)*0.32f+0.35f, cs=std::cos(angle), sn=std::sin(angle);
  for(uint32_t i=0;i<n;++i) {
    float px=0,py=0,pz=0;
    for(uint32_t j=0;j<shapes;++j) if(weights[j]>0) { const auto* p=icon.getVertexData(j); if(p) { px+=p[i].x*weights[j]; py+=p[i].y*weights[j]; pz+=p[i].z*weights[j]; } }
    px-=cx; py-=cy; pz-=cz;
    float x=px*cs-pz*sn, z=px*sn+pz*cs;
    float nx=attrs[i].nx*cs-attrs[i].nz*sn, ny=-attrs[i].ny, nz=-(attrs[i].nx*sn+attrs[i].nz*cs);
    float norm=std::sqrt(nx*nx+ny*ny+nz*nz); float light=norm>0 ? 0.62f+0.38f*std::max(0.0f,(nx*0.3f+ny*0.65f+nz*0.7f)/norm) : 1;
    transformed[i]={SIZE*0.5f+x*scale,SIZE*0.5f+py*scale,-z, attrs[i].u/4096.0f,attrs[i].v/4096.0f,
      colors[i].r*light, colors[i].g*light, colors[i].b*light, icon.hasAlpha()?float(colors[i].a):255.0f};
  }
  pixels.assign(SIZE*SIZE,0); std::vector<float> depth(SIZE*SIZE,-std::numeric_limits<float>::infinity());
  const uint16_t* texture=icon.getTextureData();
  auto edge=[](const V& a,const V& b,float x,float y) { return (x-a.x)*(b.y-a.y)-(y-a.y)*(b.x-a.x); };
  for(uint32_t i=0;i+2<n;i+=3) {
    const V &a=transformed[i],&b=transformed[i+1],&c=transformed[i+2];
    float area=edge(a,b,c.x,c.y); if(std::fabs(area)<0.001f) continue;
    int x0=std::max(0,int(std::floor(std::min({a.x,b.x,c.x})))),x1=std::min(SIZE-1,int(std::ceil(std::max({a.x,b.x,c.x}))));
    int y0=std::max(0,int(std::floor(std::min({a.y,b.y,c.y})))),y1=std::min(SIZE-1,int(std::ceil(std::max({a.y,b.y,c.y}))));
    for(int y=y0;y<=y1;++y) for(int x=x0;x<=x1;++x) {
      float wa=edge(b,c,x+0.5f,y+0.5f)/area, wb=edge(c,a,x+0.5f,y+0.5f)/area, wc=1-wa-wb;
      if(wa<0 || wb<0 || wc<0) continue;
      float z=wa*a.z+wb*b.z+wc*c.z; size_t p=size_t(y)*SIZE+x; if(z<=depth[p]) continue;
      float alpha=wa*a.a+wb*b.a+wc*c.a; if(alpha<1) continue;
      float r=wa*a.r+wb*b.r+wc*c.r,g=wa*a.g+wb*b.g+wc*c.g,bl=wa*a.b+wb*b.b+wc*c.b;
      if(texture) {
        float u=wa*a.u+wb*b.u+wc*c.u,v=wa*a.v+wb*b.v+wc*c.v;
        int tx=int(std::floor(u*128))%128,ty=int(std::floor(v*128))%128; if(tx<0)tx+=128; if(ty<0)ty+=128;
        uint16_t tex=texture[ty*128+tx]; r*=((tex&31)*255.0f/31)/128; g*=(((tex>>5)&31)*255.0f/31)/128; bl*=(((tex>>10)&31)*255.0f/31)/128;
      } else { r*=2;g*=2;bl*=2; }
      auto byte=[](float v) { return uint32_t(std::max(0.0f,std::min(255.0f,v))); };
      pixels[p]=byte(r)|(byte(g)<<8)|(byte(bl)<<16)|(byte(alpha)<<24); depth[p]=z;
    }
  }
  return true;
}
