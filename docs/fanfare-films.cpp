// Render with the commands in fanfare-films-brief.md. Coordinates use a 1920 x 1080 stage.
#include <cairo/cairo.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <random>
#include <string>

constexpr double tau = 6.28318530718;
constexpr int gold = 0xffb32d, white = 0xfff6cb;
cairo_t *c;
std::mt19937 rng;
double random01() { return rng() / 4294967296.; }
double unit(double n) { return std::clamp(n, 0., 1.); }

void tint(int rgb, double alpha = 1) {
    cairo_set_source_rgba(c, (rgb >> 16)/255., ((rgb >> 8)&255)/255., (rgb&255)/255., alpha);
}

void glow(double x, double y, double radius, int rgb, double a) {
    if (a <= 0 || x < -radius || y < -radius || x > 1920+radius || y > 1080+radius) return;
    auto g = cairo_pattern_create_radial(x,y,0,x,y,radius);
    for (double r : {0., .2, .5, 1.})
        cairo_pattern_add_color_stop_rgba(g,r,(rgb>>16)/255.,((rgb>>8)&255)/255.,(rgb&255)/255.,a*pow(1-r,3));
    cairo_set_source(c,g);
    cairo_rectangle(c,x-radius,y-radius,2*radius,2*radius);
    cairo_fill(c);
    cairo_pattern_destroy(g);
}

void line(double x, double y, double u, double v, double w) {
    cairo_move_to(c,x,y);
    cairo_line_to(c,u,v);
    cairo_set_line_width(c,w);
    cairo_stroke(c);
}

void star(double x, double y, double size) {
    glow(x,y,3*size,gold,.85);
    tint(white);
    for (int i=0; i<8; ++i) {
        double r = size * (i%2 ? .12 : 1);
        cairo_line_to(c,x+r*cos(i*tau/8),y+1.4*r*sin(i*tau/8));
    }
    cairo_fill(c);
}

void stage(double t, double age, bool sting) {
    double rise = sting ? .15 : unit(t/5);
    double speed = sting ? t*.4 : age<0 ? .48*t+.13*t*t : 5.65+.35*age;
    tint(0x070f31);
    cairo_paint(c);
    cairo_set_operator(c,CAIRO_OPERATOR_ADD);
    glow(960,410,1550,0x183fa2,.85);
    for (int side=0; side<2; ++side) {
        cairo_save(c);
        if (side) { cairo_translate(c,1920,0); cairo_scale(c,-1,1); }
        // Feathered cones from the footlights.
        for (int j=0; j<3; ++j) {
            cairo_save(c);
            cairo_translate(c,90+114*j,1120);
            cairo_rotate(c,.36+.48*sin(speed+j*2.3+side*.45));
            for (int i=1; i<=12; ++i) {
                tint(j==1 ? 0x9ae6ff : 0x436eff,(.016+.019*rise)/12*(13-i));
                cairo_move_to(c,-8,0);
                cairo_line_to(c,-18*i,-1850);
                cairo_line_to(c,18*i,-1850);
                cairo_line_to(c,8,0);
                cairo_fill(c);
            }
            cairo_restore(c);
        }
        glow(220,1040,620,0x477fff,.86);
        if (!sting) {
            // Curved illuminated wings.
            for (int i=0; i<4; ++i) {
                double r=1040+i*31;
                tint(i==1 ? 0x3364cf : gold, (.24+.52*rise)*(i==3 ? .42 : 1));
                cairo_arc(c,930,88,r,1.84,3.27);
                cairo_set_line_width(c,i==1 ? 31 : i==2 ? 6 : 2);
                cairo_stroke(c);
            }
            for (int i=0; i<22; ++i) {
                double a=2.01+.048*i, x=930+1071*cos(a), y=88+1071*sin(a);
                double b=.5+.5*cos(i*.56+speed*5);
                glow(x,y,58,gold,b);
                tint(white,.45+.55*b);
                cairo_arc(c,x,y,5,0,tau);
                cairo_fill(c);
            }
        }
        cairo_restore(c);
    }
}

void firework(double x, double y, double age, double size, int color) {
    if (age<0 || age>2.2) return;
    glow(x,y,size*1.8,color,exp(-4*age));
    for (int i=0; i<68; ++i) {
        double a=i*2.4, r=size*(.42+.58*random01()), life=1.1+random01();
        double fade=unit((life-age)*2);
        if (!fade) continue;
        double px=x, py=y;
        for (int j=0; j<=7; ++j) {
            double s=std::max(0.,age-.041*j*(1+age));
            double d=r*(1-exp(-3*s));
            double u=x+d*cos(a), v=y+d*sin(a)+64*s*s;
            if (!j) {
                glow(u,v,19,color,fade);
                tint(white,fade);
                line(u-1,v,u+1,v,4);
            } else {
                tint(color,fade*(8-j)*.11);
                line(px,py,u,v,3.2-.34*j);
            }
            px=u; py=v;
        }
    }
}

void celebrate(double s, bool sting) {
    double y=sting ? 540 : 205;
    double flash=exp(-s*4)*(sting ? .55 : 1);
    glow(960,y,1450,gold,.52+flash);
    glow(960,y,1100,white,flash);
    for (int i=0; i<100; ++i) {
        double a=i*tau/100+.04*random01()+.023*s;
        double r=400+1100*random01(), w=.002+.024*random01();
        tint(gold,(flash+.045)*random01());
        cairo_move_to(c,960,y);
        cairo_line_to(c,960+r*cos(a-w),y+r*sin(a-w));
        cairo_line_to(c,960+r*cos(a+w),y+r*sin(a+w));
        cairo_fill(c);
    }
    for (int i=0; i<(sting ? 82 : 180); ++i) {
        double a=random01()*tau, d=(1-exp(-3*s))*(450+1700*random01());
        double x=960+d*cos(a), v=y+d*sin(a)+150*s*s;
        double fade=unit(1.45-s);
        if (fade) {
            tint(white,fade);
            line(x,v,x-d*.19*cos(a),v-d*.19*sin(a),2+3*random01());
            star(x,v,4+10*random01());
        }
    }
    if (!sting) {
        for (int i=0; i<10; ++i) {
            double start=.32+i*1.09+(i%2)*(-.7);
            firework(i%2 ? 1575 : 345,320+118*(i%4),s-start,325,i%3==1 ? 0x59cdff : gold);
        }
    }
    cairo_set_operator(c,CAIRO_OPERATOR_OVER);
    rng.seed(524);
    constexpr int colors[]={gold,white,0xffda58,0xff9130,0x50eaff,0xff5079,0xb697ff};
    for (int i=0; i<(sting ? 105 : 440); ++i) {
        double a=random01()*tau, r=380+1350*random01(), k=random01();
        double spin=4+5*random01(), z=6+17*k*k;
        double x=960+r*cos(a)*(1-exp(-3*s)), v=y+.66*r*sin(a)*(1-exp(-3*s))+85*s*s;
        if (i>=200) {
            x=1920*random01()+60*sin(a+s*1.6);
            v=s*(85+130*k)-1500*random01();
            if (v>1200) v=fmod(v+300,1500)-300;
        }
        x+=36*sin(spin*s*.36+a);
        if (x < -50 || x>1970 || v < -50 || v>1130) continue;
        cairo_save(c);
        cairo_translate(c,x,v);
        cairo_rotate(c,a+spin*s*.45);
        double face=cos(spin*s+a);
        tint(face>0 ? colors[i%7] : i%7<4 ? 0xba620c : 0x6182cc,unit(1.55-.08*s));
        cairo_rectangle(c,-z*.32,-z*face/2,z*.64,z*face);
        cairo_fill(c);
        cairo_restore(c);
    }
}

int main(int argc,char **argv) {
    bool sting=argc==2 && std::string(argv[1])=="round";
    int w=sting ? 1280 : 1920, h=w*9/16;
    auto surface=cairo_image_surface_create(CAIRO_FORMAT_RGB24,w,h);
    c=cairo_create(surface);
    cairo_scale(c,w/1920.,w/1920.);
    cairo_set_line_cap(c,CAIRO_LINE_CAP_ROUND);
    for (int f=0; f<(sting ? 120 : 600); ++f) {
        double t=f/30., s=(f-(sting ? 6 : 150))/30.;
        rng.seed(42);
        cairo_set_operator(c,CAIRO_OPERATOR_OVER);
        stage(t,s,sting);
        for (int i=0; i<124; ++i) {
            double x=1920*random01(), y=1080*random01(), p=random01();
            double b=.5+.5*sin(t*(1+p*2)+i);
            glow(x,y,12+80*p*p,gold,b*(s<0 ? .16 : .46));
            if (b>.81) star(x,y,(b-.81)*(s<0 ? 32 : 78));
        }
        if (s>=0) celebrate(s,sting);
        cairo_surface_flush(surface);
        if (cairo_status(c) || fwrite(cairo_image_surface_get_data(surface),4,w*h,stdout)!=size_t(w*h)) return 1;
    }
    cairo_destroy(c);
    cairo_surface_destroy(surface);
}
