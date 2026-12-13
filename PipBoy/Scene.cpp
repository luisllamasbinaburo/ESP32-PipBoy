// SPDX-License-Identifier: Apache-2.0
#include "Scene.h"
#include <math.h>
#include <stdlib.h>
#include <algorithm>
#include <new>

namespace nature {
constexpr int W=240,H=135;
static int sat(int n) { return n<0?0:n>255?255:n; }
static uint16_t rgb(int r,int g,int b) {
    return uint16_t((sat(r)>>3)<<11 | (sat(g)>>2)<<5 | (sat(b)>>3));
}

bool Scene::begin(int w,int h) {
    if (w< W/2 || w>2*W || h<H/2 || h>2*H) return false;
    pixels_.reset(new(std::nothrow) uint16_t[W*H]);
    if (!pixels_) return false;
    w_=w; h_=h; clock_=0; theme_=config::InitialTheme%3; paused_=false;
    mode_=config::InitialMode%5;
    for (auto& index:selection_) index=0;
    update(0);
    return true;
}
void Scene::update(uint32_t dt) {
    if (!paused_) {
        clock_=(clock_+dt%240000)%240000;
    }
    draw(clock_*.001f,mode_);
}
void Scene::composeRows(int y,int count,uint16_t* out,bool swap) const {
    if (!out || y<0 || y>=h_ || count<1 || count>h_-y) return;
    for (int j=y;j<y+count;j++) {
        const auto* row=pixels_.get()+(j*H/h_)*W;
        for (int i=0;i<w_;i++) {
            uint16_t c=row[i*W/w_];
            *out++=swap?uint16_t((c<<8)|(c>>8)):c;
        }
    }
}

namespace {
enum Ink { off=0, grid=31, dim=85, mid=154, lit=222, white=255 };

// Column masks, least significant bit at the top.
const uint8_t font[][5]={
    {62,81,73,69,62},{0,66,127,64,0},{98,81,73,73,70},{34,65,73,73,54},
    {24,20,18,127,16},{39,69,69,69,57},{62,73,73,73,50},{1,113,9,5,3},
    {54,73,73,73,54},{38,73,73,73,62},
    {126,9,9,9,126},{127,73,73,73,54},{62,65,65,65,34},{127,65,65,65,62},
    {127,73,73,73,65},{127,9,9,9,1},{62,65,73,73,122},{127,8,8,8,127},
    {0,65,127,65,0},{32,64,65,63,1},{127,8,20,34,65},{127,64,64,64,64},
    {127,2,12,2,127},{127,4,8,16,127},{62,65,65,65,62},{127,9,9,9,6},
    {62,65,81,33,94},{127,9,25,41,70},{38,73,73,73,50},{1,1,127,1,1},
    {63,64,64,64,63},{31,32,64,32,31},{127,32,24,32,127},{99,20,8,20,99},
    {3,4,120,4,3},{97,81,73,69,67},{8,8,8,8,8},{64,32,16,8,4},{0,96,96,0,0}
};

struct Panel {
    uint16_t* p;
    void dot(int x,int y,int c) {
        if (unsigned(x)<W && unsigned(y)<H) p[y*W+x]=c;
    }
    void box(int x,int y,int w,int h,int c) {
        for(int j=y;j<y+h;j++) for(int i=x;i<x+w;i++) dot(i,j,c);
    }
    void frame(int x,int y,int w,int h,int c) {
        box(x,y,w,1,c); box(x,y+h-1,w,1,c);
        box(x,y,1,h,c); box(x+w-1,y,1,h,c);
    }
    void line(int x,int y,int u,int v,int c) {
        int n=std::max(abs(u-x),abs(v-y));
        if (!n) { dot(x,y,c); return; }
        for(int i=0;i<=n;i++) dot(x+(u-x)*i/n,y+(v-y)*i/n,c);
    }
    void text(int x,int y,const char* s,int c=lit,int scale=1) {
        for(;*s;s++,x+=6*scale) {
            int k=*s>='0' && *s<='9'?*s-'0':*s>='A' && *s<='Z'?*s-'A'+10:
                *s=='-'?36:*s=='/'?37:*s=='.'?38:-1;
            if(k<0) continue;
            for(int i=0;i<5;i++) for(int j=0;j<7;j++)
                if(font[k][i]&(1<<j)) box(x+i*scale,y+j*scale,scale,scale,c);
        }
    }
    void bar(int x,int y,int n) {
        frame(x,y,38,7,mid);
        for(int i=0;i<n;i++) box(x+2+5*i,y+2,4,3,lit);
    }
    void status(float t,int s) {
        // Survey droid. Feet stay planted as the suspension moves.
        int bob=int(1.9f*sinf(t*5)),y=37+bob;
        for(int side:{-1,1}) {
            int x=120+side*9;
            box(x-4,83,9,15,mid); box(x-6,97,13,5,lit);
            box(x-4,92,9,2,off); box(x-5,103,11,1,dim);
            x=120+side*22;
            int lift=side>0?int(4*sinf(t*6)):0;
            box(x-4,y+29,9,9,lit); box(x-3,y+39,7,7+lift,mid);
            frame(x-4,y+46+lift,9,7,lit); box(x-2,y+51+lift,5,3,off);
        }
        box(105,y+26,31,24,lit); box(108,y+30,25,15,off);
        for(int i=0;i<4;i++) box(111+i*3,y+34,2,7,mid);
        box(126,y+34,4,4,lit);
        box(119,y-9,2,10,lit); box(117,y-12,6,5,sinf(t*9)>0?white:dim);
        box(98,y+7,45,11,mid); box(102,y,37,24,lit); box(106,y-2,29,28,lit);
        box(105,y+3,31,16,off); box(108,y+1,25,20,off);
        int blink=cosf(t*3)>.98f?1:8;
        for(int x:{112,125}) box(x,y+11-blink/2,4,blink,white);
        box(115,y+23,11,1,dim);
        const char* names[]={"VITALS","ARMOR","POWER"};
        text(10,25,names[s]); text(183,25,"UNIT 07",mid);
        for(int i=0;i<4;i++) {
            bool right=i%2,low=i>1;
            int x=right?174:28,a=right?174:65,b=right?162:77;
            int r=low?86:46;
            bar(x,r,7-(i+s*2)%5);
            line(a,r+3,b,r+3,dim); line(b,r+3,right?89+58:93,low?79:59,dim);
        }
    }
    void inventory(float t,int s) {
        const char* items[]={"CELL","WATER","TOOL KIT"};
        const char* counts[]={"08","03","01"};
        text(10,26,"PACK",mid); text(88,26,"QTY",mid);
        for(int i=0;i<3;i++) {
            int y=43+i*21;
            if(i==s) box(7,y-4,105,15,lit);
            text(11,y,items[i],i==s?off:lit);
            text(92,y,counts[i],i==s?off:lit);
        }
        box(118,25,1,80,dim);
        int y=36+int(2*sinf(t*4));
        if(s==0) {
            frame(163,y,26,47,lit); box(170,y-5,12,5,lit);
            for(int i=0;i<5;i++) box(166,y+37-8*i,20,6,i==4?dim:lit);
        } else if(s==1) {
            box(168,y-3,16,8,lit); frame(163,y+5,26,7,mid);
            frame(158,y+11,36,36,lit); box(161,y+21,30,23,mid);
            for(int x=161;x<191;x++) box(x,y+20+int(2*sinf(x*.3f+t*6)),1,4,lit);
        } else {
            frame(164,y+3,24,10,lit); frame(148,y+12,56,33,lit);
            box(150,y+24,52,2,mid);
            for(int x:{156,190}) box(x,y+20,6,11,lit);
            box(174,y+30,4,12,lit); box(170,y+34,12,4,lit);
        }
        bar(157,96,6-s);
    }
    void logs(float t,int s) {
        const char* titles[]={"LOST SIGNAL","DUST FRONT","BASE CAMP"};
        const char* lines[]={"CHECK THE RELAY","FIND SHELTER","RETURN TO CAMP"};
        const char* ids[]={"LOG 01/03","LOG 02/03","LOG 03/03"};
        text(12,27,ids[s],mid); text(178,27,"ARCHIVE",mid);
        box(12,39,214,1,dim);
        text(12,50,titles[s],white,2);
        text(12,77,lines[s]); if(sinf(t*9)>0) box(107,76,5,9,lit);
        for(int i=0;i<3;i++) box(12+72*i,98,68,4,i==s?lit:dim);
    }

    void map(float t,int s) {
        for(int x=8;x<232;x++) {
            for(int y=22;y<110;y++) {
                if(x%16==8 || y%16==2) dot(x,y,grid);
                float dx=x-60,dy=y-56;
                int contour=int(dx*dx+dy*dy+860*sinf(x*.08f+y*.09f)+1000*cosf(y*.11f));
                if(abs(contour%1800)<60) dot(x,y,dim);
            }
            int river=60+int(21*sinf(x*.049f)+9*sinf(x*.08f));
            box(x,river,1,6,dim); box(x,river+1,1,4,grid);
        }
        const int xs[]={72,183,129},ys[]={48,54,93};
        for(int i=0;i<3;i++) {
            int x=xs[i],y=ys[i];
            for(int k=0;k<32;k+=2) box(32+(x-32)*k/32,94+(y-94)*k/32,2,2,i==s?lit:dim);
            box(x-6,y-6,13,13,off); frame(x-5,y-5,11,11,mid);
            box(x-2,y-2,5,5,lit);
            if(i==s) {
                int r=8+int(t*9)%7;
                frame(x-r,y-r,2*r+1,2*r+1,white);
            }
        }
        for(int i=0;i<10;i++) box(32-i/2,88+i,1+2*(i/2),1,white);
        box(192,91,40,19,off); text(197,97,"500 M"); box(196,106,32,1,lit);
    }
    void radio(float t,int s) {
        const char* freq[]={"89.4","97.8","105.2"};
        text(12,27,freq[s],white,2); text(80,34,"MHZ");
        text(171,34,"FM  /  SIM",mid);
        for(int i=0;i<=100;i++) box(20+2*i,50,1,i%10?5:10,mid);
        box(34+int(s*80),46,3,17,white);
        frame(10,68,220,40,dim);
        for(int x=20;x<230;x+=10) box(x,69,1,38,grid);
        int prev=88;
        for(int x=11;x<229;x++) {
            float a=x*(.16f+.08f*s)-t*9;
            int y=88+int((11+5*sinf(.043f*x+t*4))*sinf(a)+2*sinf(a*3));
            line(x,prev,x,y,lit); prev=y;
        }
    }

    // Apply the phosphor ramp after drawing, reusing the intensity buffer.
    void crt(int theme,int sweep) {
        uint16_t ramp[2][256];
        for(int i=0;i<256;i++) for(int row=0;row<2;row++) {
            int v=i*(row?8:10)/10;
            ramp[row][i]=theme==0?rgb(v*2/5,12+v,v/2):
                         theme==1?rgb(12+v,6+v*3/4,v/4):rgb(v/2,9+v,14+v);
        }
        for(int y=0;y<H;y++) {
            int left=0;
            for(int x=0;x<W;x++) {
                int i=y*W+x,center=p[i],right=x<W-1?p[i+1]:0;
                int v=center+(left+right)/9+(abs(sweep-y)<3?9:0);
                p[i]=ramp[y%2][sat(v)];
                left=center;
            }
        }
    }
};
}

void Scene::draw(float t,int mode) {
    Panel ui{pixels_.get()};
    std::fill_n(ui.p,W*H,0);
    const char* tabs[]={"STAT","INV","DATA","MAP","RADIO"};
    ui.box(4,17,232,1,lit);
    for(int i=0;i<5;i++) {
        int x=5+i*46;
        if(i==mode) {
            ui.frame(x,2,46,16,lit); ui.box(x+1,17,44,1,off);
        }
        ui.text(x+11+(i==4?-3:i%2?3:0),7,tabs[i],i==mode?white:mid);
    }
    int s=selection_[mode];
    const char* footer[]={"HP 086/100","WT 14/60","TASK LOG","RELAY","NIGHT FM"};
    const char* points[]={"RELAY","RIDGE","CAMP"};
    const char* stations[]={"NIGHT FM","ORBIT","ECHO"};
    switch(mode) {
        case 0: ui.status(t,s); break;
        case 1: ui.inventory(t,s); break;
        case 2: ui.logs(t,s); break;
        case 3: ui.map(t,s); break;
        case 4: ui.radio(t,s); break;
    }
    ui.box(5,115,230,16,grid);
    ui.box(5,114,230,1,mid);
    ui.text(10,119,mode==3?points[s]:mode==4?stations[s]:footer[mode]);
    ui.text(89,119,paused_?"HOLD":"LV 12");
    ui.bar(124,119,5);
    ui.text(177,119,"AP 64/80");
    ui.crt(theme_,int(clock_/22%150)-7);
}
}  // namespace nature
