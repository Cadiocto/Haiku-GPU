// SPDX-License-Identifier: MIT
// Paired presentCompleted() benchmark in host RAM; no GPU or panel timing.
#include "N150TiledRenderer.h"
#undef RENKU_N150_TILED_RENDERER_H
#define n150_render before
#include "N150TiledRenderer.h"
#undef n150_render
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <numeric>
#include <vector>
constexpr unsigned W=1920,H=1200,B=W*H*4,N=160;
long long tick(clockid_t id) { timespec t{}; assert(clock_gettime(id,&t)==0); return t.tv_sec*1000000000LL+t.tv_nsec; }
struct Timing { std::vector<long long> w,c; };
template<class Q,class S,class R> void run(Q& q,S src,S dst,unsigned angle,const std::vector<R>& rects,Timing& t,size_t pixels) {
 typename Q::Receipt r{};
 const auto wall=tick(CLOCK_MONOTONIC),cpu=tick(CLOCK_THREAD_CPUTIME_ID);
 const auto status=q.presentCompleted(src,dst,angle,1,{1,true},rects.data(),rects.size(),r);
 t.c.push_back(tick(CLOCK_THREAD_CPUTIME_ID)-cpu); t.w.push_back(tick(CLOCK_MONOTONIC)-wall);
 assert(status==Q::Transfer::Published && r.pixels==pixels);
}
void stat(const char* label, Timing t) {
 auto report=[](std::vector<long long>& a){std::sort(a.begin(),a.end()); printf("%lld/%lld/%lld",a[N/2-1],a[(N*95+99)/100-1],a[(N*99+99)/100-1]);};
 printf("%s cpu_ns=",label);report(t.c);printf(" wall_ns=");report(t.w);const auto cpu=std::accumulate(t.c.begin(),t.c.end(),0LL);
 const auto wall=std::accumulate(t.w.begin(),t.w.end(),0LL);
 const auto late=std::count_if(t.w.begin(),t.w.end(),[](auto ns){return ns>16667000;});
 printf(" cpu_time_pct=%.2f samples_over_16_667ms=%zu\n",100.0*cpu/wall,size_t(late));
}
void compare(unsigned angle,unsigned mode) {
 std::vector<uint8_t> in(B+128),a(B+128,0xa7),b=a,reference(B,0xa7);
 auto* ia=in.data()+(64-((uintptr_t(in.data()))&63));
 auto* aa=a.data()+(64-((uintptr_t(a.data()))&63));
 auto* ba=b.data()+(64-((uintptr_t(b.data()))&63));
 for(unsigned i=0;i<B;++i) ia[i]=uint8_t(i*13u+(i>>11));
 before::DesktopQueue old; n150_render::DesktopQueue cur;
 before::Surface os{ia,B,W,H,W*4},od{aa,B,H,W,H*4};
 n150_render::Surface ns{ia,B,W,H,W*4},nd{ba,B,H,W,H*4};
 Timing first,second;
 for(unsigned i=0;i<N;++i){
  std::vector<n150_render::Rect> r;
  const int cx=70+(i*83)%1700,cy=40+(i*61)%1000;
  if(mode==0)r={{0,0,W,H}};
  if(mode==1)r={{0,0,W,unsigned(cy)},{0,cy,unsigned(cx),16},{cx+16,cy,W-cx-16,16},{0,cy+16,W,H-cy-16}};
  if(mode==2)r={{cx%300,cy%300,800,600},{1100,30,640,420}};
  if(mode==4)r={{20,30,1700,1},{30,400,1300,2},{40,800,600,3}};
  if(mode==5)r={{20,cy,1600,1},{20,cy+3,700,1},{20,cy+1,1,2},{719,cy+1,1,2}};
  if(mode==3)r={{cx%1000,cy%900,420,75},{cx%1000,cy%900+90,768,3},{1500,cy%1000,5,80}};
  std::vector<before::Rect> o;
  size_t pixels=0;
  for(auto q:r){o.push_back({q.x,q.y,q.width,q.height});pixels+=size_t(q.width)*q.height;ia[4*(q.y*W+q.x)]^=0x5c;}
  // Deliberately change a source pixel in each excluded interior.
  // An incorrect rectangle merge would overwrite a cursor/clean hole.
  if(mode==1) ia[4*((cy+7)*W+cx+7)]^=0x5d;
  if(mode==5) ia[4*((cy+1)*W+300)]^=0x5d;
  // Vary both inputs and disjoint cursor hole. Untouched output remains exact.
  if(i%2) run(old,os,od,angle,o,first,pixels);
  run(cur,ns,nd,angle,r,second,pixels);
  if(!(i%2)) run(old,os,od,angle,o,first,pixels);
  // Independent expected bytes: exclude every clean pixel, including a
  // moving cursor hole. The source change is outside the measurement.
  for(auto q:r)for(unsigned y=q.y;y<q.y+q.height;++y)
   for(unsigned x=q.x;x<q.x+q.width;++x){
    const unsigned u=angle==90?H-1-y:y,v=angle==90?x:W-1-x;
    memcpy(reference.data()+4*(v*H+u),ia+4*(y*W+x),4);
   }
  assert(!memcmp(aa,ba,B) && !memcmp(ba,reference.data(),B));
  assert(std::all_of(a.data(),aa,[](auto x){return x==0xa7;}));
  assert(std::all_of(aa+B,a.data()+a.size(),[](auto x){return x==0xa7;}));
  assert(std::all_of(b.data(),ba,[](auto x){return x==0xa7;}));
  assert(std::all_of(ba+B,b.data()+b.size(),[](auto x){return x==0xa7;}));
 }
 const char* labels[]={"whole","cursor-hole","two-window","three-mixed","thin-stripes","thin-outline"};
 printf("angle=%u mode=%s N=%u GPU=NOT_RUN PANEL=NOT_RUN\n",angle,labels[mode],N);stat("baseline",first);stat("candidate",second);
}
int main(){for(unsigned a:{90u,270u})for(unsigned m=0;m<6;++m)compare(a,m);}
