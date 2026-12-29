#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace esphome::decora_visuals {

// All coordinates are logical pixels in a tightly packed RGB565 LVGL canvas.
// No allocation or network access in the render path. Phase stops on pause.
struct Effects {
  uint16_t *pixels{};
  int w=140, h=140, levels[12]{}, peaks[12]{}, flash{};
  float phase{};
  uint32_t time_ms{};
  int16_t sine[256]{};
  Effects() {
    for (int i=0;i<256;++i) sine[i]=int(256*sinf(i*0.0245436926f));
  }
  int wave(int i) const { return sine[i&255]; }
  static uint16_t rgb(unsigned r,unsigned g,unsigned b) {
    return ((r&248)<<8)|((g&252)<<3)|(b>>3);
  }
  // Hue in 256ths of a turn, with a white floor for luminous cores.
  static uint16_t tint(int hue,int value,int white=0) {
    const int a=(hue&255)*6;
    int c=std::clamp(value,0,255), b=std::min(c,white);
    int up=b+((c-b)*(a&255)>>8), down=c-up+b;
    switch (a>>8) {
      case 0:return rgb(c,up,b);
      case 1:return rgb(down,c,b);
      case 2:return rgb(b,c,up);
      case 3:return rgb(b,down,c);
      case 4:return rgb(up,b,c);
      default:return rgb(c,b,down);
    }
  }
  void put(int x,int y,uint16_t color) {
    if (unsigned(x)<unsigned(w) && unsigned(y)<unsigned(h)) pixels[y*w+x]=color;
  }
  void line(int x,int y,int u,int v,uint16_t color) {
    if ((x<0 && u<0) || (x>=w && u>=w) || (y<0 && v<0) || (y>=h && v>=h)) return;
    const int dx=std::abs(u-x), dy=-std::abs(v-y), sx=x<u?1:-1, sy=y<v?1:-1;
    int err=dx+dy;
    for (;;) {
      put(x,y,color);
      if (x==u && y==v) break;
      const int e=2*err;
      if (e>=dy) {err+=dy;x+=sx;}
      if (e<=dx) {err+=dx;y+=sy;}
    }
  }
  void clear(uint16_t color=0) { std::fill_n(pixels,w*h,color); }
  int bass() const {return (levels[0]+levels[1]+levels[2])/3;}
  int drive() const {return (bass()+levels[5]+levels[8]+flash)/4;}
  void equalizer() {
    const int pitch=(w-8)/12, rows=h==140 ? 19 : 36;
    const int dy=h==140 ? 6 : 8;
    for (int i=0;i<12;++i) {
      const int x=(w-12*pitch)/2+i*pitch+1;
      for (int j=0;j<rows;++j) {
        const int y=h-25-j*dy;
        int n=j*18/(rows-1), t=std::max(0,n-9);
        uint16_t c=rgb(17,37,58);
        if (j*255<levels[i]*rows)
          c=rgb(25+24*t,235-std::min(n*11,170),165+std::min(10*n,90)-t*t);
        if (peaks[i]>0 && j==(peaks[i]*(rows-1)+127)/255) c=rgb(220,255,250);
        for (int row=0;row<dy-2;++row) {
          int inset=row==0 || row==dy-3;
          std::fill_n(pixels+(y+row)*w+x+inset,pitch-3-2*inset,c);
        }
      }
    }
  }
  void orbit(int dt) {
    // Three ribbons react independently to bass, mids and treble.
    const float low=(levels[0]+levels[1]+levels[2])/765.f;
    const float mid=(levels[4]+levels[5]+levels[6])/765.f;
    const float high=(levels[8]+levels[9]+levels[10])/765.f;
    const float energy=low+mid+high;
    if (energy==0 && !flash) return;
    phase=fmodf(phase+dt*(.0005f+.0013f*low),6.2831853f);
    for (int i=0;i<640;++i) {
      const float a=i*(6.2831853f/640);
      const float x=cosf(a),y=sinf(a);
      const float swell=low*10*sinf(3*a+phase)+mid*6*cosf(5*a-2*phase);
      const float ripple=high*4*sinf(9*a+3*phase);
      const float r=34+8*low+flash*.025f;
      const float pos[]={r+swell+ripple, r+5-swell*.55f+ripple, r-7+swell*.65f-ripple};
      for (int band=0;band<3;band++) {
        const float radius=std::clamp(pos[band],8.f,62.f);
        for (int j=-5;j<=5;j++) {
          const int px=int(w/2+x*(radius+j)*w/140),py=int(h/2+y*(radius+j)*h/140);
          auto &p=pixels[py*w+px];
          const int strength=230/(1+j*j);
          const int red=band==1 ? strength : (band==0 ? strength/7 : strength/5);
          const int green=band==1 ? strength/3 : (band==0 ? strength : strength*3/5);
          const int blue=band==2 ? strength : strength*4/5;
          p=rgb(std::max<int>((p>>8)&248,red),std::max<int>((p>>3)&252,green),std::max<int>((p<<3)&248,blue));
        }
      }
      if (i%16==0) {
        const float dist=52+high*14*fabsf(sinf(i*1.7f+phase*2));
        pixels[int(h/2+y*dist*h/140)*w+int(w/2+x*dist*w/140)]=rgb(90,135+flash/3,217);
      }
    }
    for (int y=-10;y<=10;++y) for (int x=-10;x<=10;++x) {
      if (x*x+y*y<6+flash/4+12*low) pixels[(h/2+y)*w+w/2+x]=rgb(128+flash/2,243,255);
    }
  }

  void ripples(int t) {
    clear(rgb(2,3,54));
    for (int k=13;k>=0;--k) {
      const int amp=levels[std::min(11,k)], r=9+6*k+((t>>1)%6);
      const int light=std::clamp(265-24*k+amp/2+flash/5,20,255);
      for (int a=0;a<256;++a) {
        const int q=wave(a*7-t+12*k)+wave(3*a+t*2);
        const int depth=(q*(amp+32))>>15;
        const int width=std::max(1,2+(light+q/2+amp)/130-k/3);
        for (int j=0;j<width;++j) {
          if ((a*83+j*67+k*17)%256>light) continue;
          const int radius=r+j+depth;
          const int x=w/2+wave(a+64)*radius*w/(256*147);
          const int y=h*54/100+wave(a)*radius*h/(256*(h>140?183:193))-k*h/200;
          put(x,y,rgb(light,light,6));
        }
      }
    }
  }
  void tunnel(int t) {
    clear();
    int px[14]{},py[14]{};
    for (int i=0;i<16;++i) {
      const int z=i*16+((time_ms/36)%16);
      const int r=6+2400/(271-z)+bass()/38;
      const int cx=w/2+wave(t/3-z/3)*(270-z)/3300;
      const int cy=h/2+wave(t/4+z/4)*(270-z)/2800;
      const int hue=181+int(time_ms/470)+i*3;
      const auto edge=tint(hue,48+z, z*z/420);
      int first_x=0,first_y=0,last_x=0,last_y=0;
      for (int j=0;j<14;++j) {
        int a=j*256/14+t/5+z/6;
        int d=r+(wave(3*a+t)*levels[j%12]*r>>19);
        int x=cx+wave(a+64)*d/256, y=cy+wave(a)*d*h/(256*w);
        if (i) line(px[j],py[j],x,y,tint(hue+18,25+z*3/5,z/4));
        if (j) line(last_x,last_y,x,y,edge);
        else {first_x=x;first_y=y;}
        last_x=px[j]=x; last_y=py[j]=y;
      }
      line(last_x,last_y,first_x,first_y,edge);
    }
    for (int i=0;i<20;++i) {
      int a=79*i+t/6,d=10+int((time_ms/20+i*59)%105);
      int len=1+levels[i%12]/40;
      line(w/2+wave(a)*d/256,h/2+wave(a+64)*d/180,
           w/2+wave(a)*(d+len)/256,h/2+wave(a+64)*(d+len)/180,rgb(208,185,240));
    }
  }
  // Synthesize traces from the shared twelve bands, including on Sendspin
  // which provides no time-domain samples. Older traces drift behind the core.
  int trace(int y,int t,int n) const {
    int k=(y*12/h+n)%12;
    return ((wave(y*31+t*4+n*71)+wave(67*y-t*3)+wave(9*y+t+n*53))*
            (levels[k]+50+flash/4))>>13;
  }
  void nostalgia(int style,int t) {
    const bool twin=style==3, falls=style==4;
    int hue=(twin?160:falls?128:39)+int(time_ms/470);
    if (twin) hue=(hue%256)*14/256*256/14;
    int start=falls?h/5:0;
    clear(tint(hue,17));
    if (falls) {
      // Scanline gradient with an expanding cone of colored light.
      uint16_t palette[128];
      for (int j=0;j<128;++j) palette[j]=tint(hue,24+2*j,j>94?(j-94)*7:0);
      for (int y=0;y<h;++y) {
        int spread=20+std::min(y,h-y)*100/h+drive()/8+wave(y*4+t)/55;
        int step=4096/spread;
        int lum=121-std::abs(y-h/2)*78/h+flash/20;
        for (int x=0;x<w/2;++x) {
          auto c=palette[std::clamp(lum-((w/2-x)*step>>6),0,127)];
          pixels[y*w+x]=pixels[y*w+w-x-1]=c;
        }
      }
    }
    for (int n=0;n<(twin?2:1);++n) {
      int base=twin?(n?3:1)*w/4:w/2;
      for (int j=9;j>=0;--j) {
        int prev=0;
        auto c=tint(hue+j,255-j*(falls?7:22),j==0?255:falls?230-11*j:0);
        for (int y=start;y<h;y+=2) {
          int drift=twin?(n?-1:1)*j*3:falls?0:wave(y*2+t-j*6)*j/64;
          int x=base+drift+trace(y,t-j*3,n)*(falls?3+j:5)/5;
          if (falls) x=base+(x-base)*std::min(h-y,h/4)/(h/4);
          if (y>start) line(prev,y-2,x,y,c);
          prev=x;
        }
      }
    }
  }

  // Q12 phase accumulates speed instead of multiplying elapsed time by
  // changing levels. A kick can accelerate the sweep without jumping phase.
  uint32_t silk_phase{};
  void silk_ribbon(int dt) {
    clear(rgb(20,20,20));
    const int low=bass();
    const int mid=(levels[3]+levels[4]+levels[5]+levels[6]+levels[7])/5;
    const int high=(levels[8]+levels[9]+levels[10]+levels[11])/4;
    silk_phase+=dt*(2*low+mid+flash);
    const int angle=(silk_phase>>12)&255;
    // One envelope per column. A soft colored skirt follows each edge
    // while the bright threads inside twist and cross independently.
    const int energy=(low+mid+high)/3;
    const int twist=14+mid/10+flash/14;
    const int halo=h*(24+energy/4+flash/10)/512;
    int prev[24]{};
    for (int x=0;x<w;++x) {
      const int k=std::min(10,x*11/w), frac=x*11-k*w;
      const int local=(levels[k]*(w-frac)+levels[k+1]*frac)/w;
      const int pos=x*256/w;
      const int power=(2*low+local)/3;
      const int amplitude=44+power*(665-power)/295+flash/3;
      const int detail=wave(pos*5-2*angle)*high/8;
      const int fold=std::abs(wave(2*pos+angle));
      const int span=3+h*(22+mid/2+flash/4)*(82+fold)/490000;
      const int hue=energy*(112+wave(pos+angle)/6)/160+local/10;
      const int light=126+local/3+flash/5;
      int top=h,bottom=0,points[24];
      for (int i=0;i<24;++i) {
        const int a=angle+(i-12)*twist/12;
        const int thread=wave(pos+a)+wave(pos*2-a)/2;
        const int ripple=wave(6*pos+3*a)*high/12;
        const int y=h/2+((thread*amplitude+detail+ripple)*h)/560000+
                    span*wave(pos*2+angle+i*11)/256;
        top=std::min(top,y);
        bottom=std::max(bottom,y);
        points[i]=y;
      }
      // Fit the glow to the actual edges, even where strands cross over.
      const auto core=tint(hue,light,light/3);
      for (int y=top;y<=bottom;++y) put(x,y,core);
      for (int j=0;j<halo;++j) {
        const int t=(halo-j)*256/halo;
        const auto glow=tint(hue,22+(light*t*t>>16),18);
        put(x,top-1-j,glow);
        put(x,bottom+1+j,glow);
      }
      const auto silk=tint(hue,235+flash/6,155+energy/4+flash/7);
      const auto sheen=tint(hue,255,208+flash/6);
      for (int i=0;i<24;++i) {
        if (x) line(x-1,prev[i],x,points[i],(i%4)==0?sheen:silk);
        prev[i]=points[i];
      }
    }
  }
  // Other Wavy Form compositions. Sample fewer ribbons on the narrow panel
  // so a bright band still has visible gaps between contours.
  void ribbons(int style,int t) {
    const int hue=int(time_ms/510);
    if (style==8) {
      clear(rgb(44,15,15));
      for (int ring=0;ring<25;++ring) {
        auto c=tint(hue+ring*6,115+levels[ring%12]/2,ring);
        for (int a=0;a<256;a+=2) {
          int lobes=wave(a*6+t+ring*3)+wave(a*12-t);
          int r=6+ring*4+lobes*(64+levels[ring%12])/5200;
          int x=w/2+wave(a+64)*r/256, y=h/2+wave(a)*r*h/(256*w);
          put(x,y,c);
          if (flash>100) put(x+1,y,c);
        }
      }
      return;
    }
    const bool tiles=style==6, ember=style==10;
    clear(tiles?0:ember?rgb(51,30,27):rgb(36,6,10));
    int count=tiles?(h>140?8:4):ember?72:38;
    for (int i=0;i<count;++i) {
      int center=(2*i+1)*h/(count*2);
      int offset=tiles?0:ember?i*3:i*6;
      int speed=ember?t/3:tiles?t:t*2;
      int depth=std::abs(count/2-i)*2*100/count;
      int light=130+levels[i%12]/2;
      int prev=0;
      auto c=ember?tint(5+i*23/count,light-depth/2,i/2):
             tint(hue+(tiles?i*21:231+i/2),light,tiles?120:10);
      for (int x=0;x<=w;x+=2) {
        int k=std::min(11,x*12/w);
        int pos=x*256/w;
        int v=wave(pos*(tiles?3:1)+speed+offset)+wave(pos*2-speed-offset)/2;
        int frac=x*12-k*w;
        int smooth=(levels[k]*(w-frac)+levels[std::min(11,k+1)]*frac)/w;
        int amp=smooth+bass()/2+60;
        int y=center;
        if (tiles) y+=v*amp/(count*420);
        else if (ember) y+=(v+wave(pos*3+offset*2+t/2)/3)*(65+amp/4)*h/350000;
        else y+=v*amp*h/525000+wave(pos*3+offset-t)*h/5000;
        if (x) {
          if (tiles) {
            line(x-2,prev+3,x,y+3,tint(hue+i*21,74));
            line(x-2,prev-2,x,y-2,tint(hue+i*21,135));
          }
          line(x-2,prev,x,y,c);
        }
        prev=y;
      }
    }
  }
  static uint32_t mix(uint32_t n) {
    n=(n^(n>>16))*0x7feb352du;
    n=(n^(n>>15))*0x846ca68bu;
    return n^(n>>16);
  }
  // Light Fall. Only the highlights travel with time. The spectrum sets
  // each strand's hue, and a fast rise briefly warms the outer strands.
  uint32_t fall_phase{};
  int fall_previous{}, fall_surge{};
  void light_fall(int dt) {
    clear();
    const int low=(levels[1]+levels[2]+levels[3])/3;
    const int mid=(levels[4]+levels[5]+levels[6])/3;
    const int high=(levels[7]+levels[8]+levels[9]+levels[10]+levels[11])/5;
    const int strength=std::min(255,(low+mid+high)/2);
    fall_phase+=dt*(83+strength/3);
    const int motion=int(fall_phase>>9);
    for (int i=0;i<75;++i) {
      const uint32_t seed=mix(i+73);
      const int star=36+(strength*(256+wave(i*63+motion/2))>>10);
      put(seed%w,((int(seed>>16)+motion/24)&511)*h/512,rgb(star,star,star+20));
    }

    const int rise=fall_previous ? strength-fall_previous : 0;
    fall_previous=strength;
    fall_surge=std::max(fall_surge-dt/4,std::clamp((rise-9)*4,0,90));
    const int center=std::clamp(low+bass()/2-35,50,207);
    const int edge=std::clamp((mid+high)/2-16+fall_surge,10,130);
    const int n=w==172 ? 33 : 27;
    for (int i=0;i<2*n;++i) {
      const uint32_t seed=mix(i+19);
      // Sample the 12 bands symmetrically. The midpoint of each lane is
      // inside the rim (r < 256), so k+1 never exceeds the last band.
      const int r=std::abs(2*i+1-2*n)*128/n;
      const int b=r*11, k=b>>8;
      const int band=(levels[k]*(256-(b&255))+levels[k+1]*(b&255))>>8;
      const int t=std::min(256,r*3);
      int hue=167+((center*(256-t)+edge*t)>>8)+band/4
              -std::max(0,r-115)*2/3+int(seed%53)-26;
      hue=std::clamp(hue,164+int(seed%16),392);
      const int head=(int(seed&255)+motion*(9+int(seed%4))/10)&255;
      const int base=32+int((seed>>8)%48)+strength/3+band/5;
      const int reach=r*(295+r*r/90)/256;
      int prev=0,py=0;
      for (int j=0;j<=56;++j) {
        // A vertical run bends into a straight ray towards the viewer.
        const int y=j*(j+56)*(h-1)/6272;
        const int d=std::max(0,j*(j+56)/28-61), bend=std::min(68,d);
        const int turn=bend*bend+136*(d-bend);
        const int spread=r*33/100+reach*turn/15100;
        const int x=(w-1)/2+(i<n ? -1 : 1)*((spread*w+256)/512)+(i>=n);
        if (j) {
          const int glow=std::max(0,188-((head-j*256/56)&255));
          const int light=std::min(255,base+glow)*(145+std::min(111,j*3))/256;
          if (j>33 && glow>20)
            line(prev+1,py,x+1,y,tint(hue,light*(j-30)/24));
          line(prev,py,x,y,tint(hue,light,std::max(0,glow-150)));
          if (x < -1 || x>=w) break;
        }
        prev=x;
        py=y;
      }
    }
  }
  void particles(int t) {
    clear();
    for (unsigned i=0;i<360;++i) {
      uint32_t seed=mix(i+13);
      int hue=int(time_ms/600)+int(seed&255);
      int amp=levels[i%12], a=(seed>>8)&255;
      int ang=a+t/(3+i%5);
      int x=(int(seed%w)+wave(ang)*(10+amp/12)/256+w)%w;
      int y=(int((seed>>16)%h)+wave(ang+60)*(12+amp/11)/256+h)%h;
      int r=1+(amp+bass()+flash+int(i%100))/350;
      if (r>1) {
        const auto glow=tint(hue,100,45);
        for (int j=1;j<r;++j) {
          put(x-j,y,glow); put(x+j,y,glow);
          put(x,y+j,glow); put(x,y-j,glow);
        }
      }
      put(x,y,tint(hue,193+amp/3,165+amp/3));
    }
  }
  void grid(int t) {
    clear();
    // The long axis of the virtual lattice maps to screen Y (quarter turn).
    for (int u=-h/2;u<h/2;u+=5) for (int v=-w/2;v<w/2;v+=5) {
      int x=v*128/w, y=u*128/h, r=x*x+y*y;
      int band=(u+h/2)*12/h;
      int amp=levels[band];
      int swell=wave(r/42-t*2+wave(y*3+t)/4)+wave(x*3+y*2+t);
      int scale=248+r/230+swell*amp/5100;
      int px=w/2-v*scale/256+wave(u+t)/70, py=h/2+u*scale/256+wave(v*2+t)/80;
      int light=118+swell/6+amp/3;
      auto c=tint(251+amp/12+wave(t/4)/20,light,light/3);
      put(px,py,c);put(px+1,py,c);
      if (light>110) {put(px,py+1,c);put(px+1,py+1,c);}
      if (light>180) {put(px-1,py,c);put(px,py-1,c);}
    }
  }
  void render(int style,int dt) {
    time_ms+=dt;
    const int t=int(time_ms/15);
    switch (style) {
      case 1: ripples(t); break;
      case 2: tunnel(t); break;
      case 3: case 4: case 5: nostalgia(style,t); break;
      case 7: silk_ribbon(dt); break;
      case 6: case 8: case 9: case 10: ribbons(style,t); break;
      case 11: light_fall(dt); break;
      case 12: particles(t); break;
      case 13: grid(t); break;
      default: clear(rgb(6,15,32)); if (style<0) equalizer(); else orbit(dt);
    }
  }
};
}  // namespace esphome::decora_visuals
