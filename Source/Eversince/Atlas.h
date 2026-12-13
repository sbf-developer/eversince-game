#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace Atlas {
inline double hash(int x,int z) {
    uint32_t h=uint32_t(x)*374761393u+uint32_t(z)*668265263u;
    h=(h^(h>>13))*1274126177u;
    return (h^(h>>16))/4294967296.;
}
inline double smooth(double f){return f*f*(3-2*f);}
inline double mix(double a,double b,double f){return a+(b-a)*f;}
inline double noise(double x,double z,double s){
    x/=s;z/=s;
    int a=int(std::floor(x)),b=int(std::floor(z));
    double u=smooth(x-a),v=smooth(z-b);
    return mix(mix(hash(a,b),hash(a+1,b),u),mix(hash(a,b+1),hash(a+1,b+1),u),v);
}
inline int region(double x,double z){
    return (int(std::floor((x+144+24*std::sin(z/70))/288))%4+4)%4;
}
// The original map uses east/south metres. Preserve JS remainder and rounding.
inline double height(double x,double z){
    using namespace std;
    double coast=sin((z+13)/48)+.48*cos(x/34+z/55)+.65*sin(x/68)+noise(x,z,24)*.8-.45;
    double peaks=max(0.,noise(x+92,z+17,86)-.48);
    double h=39*exp(-pow(z+112+15*sin(x/13),2)/550)*(.4+noise(x,z,16))
        +coast*7+peaks*peaks*240+noise(x,z,8)*1.3-.6;
    if(region(x,z)==1)h+=max(0.,1-abs(fmod(fmod(x+24*sin(z/70)+288,1152.)+1152.,1152.)-576)/144)*noise(x,z,41)*38;
    if(h>21)h+=smooth(min(1.,(h-21)/16))*(7.2*(1-abs(2*noise(x+z*.32,z*.61,8)-1))+2.7*noise(x+83,z,3.8)-3.1);
    if(h< -4)h-=min(82.,pow(-h-4,2)*.81);
    double a=x+64-floor((x+64)/384+.5)*384,b=z-64-floor((z-64)/384+.5)*384;
    if(abs(a)>39||b>42||b< -148)return h;
    double d=hypot(a*.88,b),channel=abs(a-6*sin((b+12)*.11)-2*sin((b+12)*.31));
    if(d<32)h=mix(clamp((d-18)*.61,-9.8,2.6),h,smooth(max(0.,(d-23)/9)));
    if(b< -9&&channel<11)h=mix(h,min(h,-3.1+.112*channel*channel),smooth(min({1.,(-9-b)/9,(148+b)/25,(11-channel)/6})));
    if(b>14&&abs(a)<22)h=mix(h,12+noise(x,z,6)*4,smooth(min({1.,(b-14)/6,(42-b)/14,(22-abs(a))/11})));
    if(abs(a-7)<5&&abs(b-16)<5)h=mix(h,.87,smooth(min({1.,(5-abs(a-7))/2,(5-abs(b-16))/2})));
    if(abs(a)<3.8&&b>=10&&b<=18)h=mix(h,b<=14?-1.28:(b-14)*3.1,min(1.,(3.8-abs(a))*.8));
    return h;
}
inline double ground(double x,double z){
    double a=2*std::floor(x/2),b=2*std::floor(z/2),u=(x-a)/2,v=(z-b)/2,s=2;
    if(u+v>1){a+=2;b+=2;u=1-u;v=1-v;s=-2;}
    return height(a,b)*(1-u-v)+height(a+s,b)*u+height(a,b+s)*v;
}
enum class Treaty { Peace,Alliance,War };
struct State {
    int owner=0,people=120,food=64,wealth=50,years=0;
    Treaty border=Treaty::Peace;
};
struct Society {
    std::array<State,4> states{};
    int turn=0;
    Society(){for(int i=0;i<4;i++)states[i].owner=i;states[0].border=Treaty::Alliance;}
    void advance(){
        ++turn;
        for(int i=0;i<4;i++){
            auto& a=states[i];auto& b=states[(i+1)%4];
            a.food=std::clamp(a.food+int(hash(i,turn)*20)-a.people/14,0,120);
            if(a.owner!=i&&++a.years>12&&hash(turn,i)<.18){a.owner=i;a.years=0;}
            if(hash(i+76,turn)<.14){
                double r=hash(turn,i+80);
                a.border=r<.22?Treaty::War:r<.68?Treaty::Peace:Treaty::Alliance;
            }
            if(a.border==Treaty::War){
                if(a.people>20){a.people--;b.people++;}
                a.wealth=std::max(0,a.wealth-3);
                if(hash(i+10,turn)<.12){
                    auto& loser=a.wealth+a.people<b.wealth+b.people?a:b;
                    loser.owner=(&loser==&a?b:a).owner;loser.years=0;a.border=Treaty::Peace;
                }
            }else if(a.food>b.food+6){
                int quantity=a.border==Treaty::Alliance?6:2;
                a.food-=quantity;b.food+=quantity;a.wealth=std::min(100,a.wealth+quantity);
            }
            if(a.food<16&&b.food>24&&a.people>20){a.people--;b.people++;}
        }
    }
};
}
