#pragma once
#include <algorithm>
#include <cmath>

namespace Motion {
enum Gear { Fists, Axe, Sword, Bow, Rifle, Count };
struct Cue { double contact, duration; };
constexpr Cue Timing[]={{.14,.42},{.27,.64},{.24,.71},{.46,.86},{.08,.44}};

struct Action {
    Gear gear=Fists;
    double elapsed=0;
    int charges=4;
    bool active=false, loading=false, left=false;

    bool start(bool reload=false){
        if(active || (reload && (gear!=Rifle || charges==4)))return false;
        loading=reload || (gear==Rifle && !charges);
        if(gear==Fists && !loading)left=!left;
        elapsed=0;
        active=true;
        return true;
    }
    void cancel(){active=loading=false;elapsed=0;}
    bool tick(double dt){
        if(!active)return false;
        const auto cue=Timing[gear];
        const double before=elapsed;
        elapsed+=dt;
        const bool hit=!loading && before<cue.contact && elapsed>=cue.contact;
        if(hit && gear==Rifle)--charges;
        if(elapsed>=(loading?1.32:cue.duration)){
            if(loading)charges=4;
            cancel();
            if(gear==Rifle && charges==0)start(true);
        }
        return hit;
    }
    double weight() const {
        if(!active)return 0;
        if(loading)return std::sin(elapsed*3.14159265/1.32);
        const auto cue=Timing[gear];
        const double x=elapsed<cue.contact?elapsed/cue.contact:(cue.duration-elapsed)/(cue.duration-cue.contact);
        return x*x*(3-2*x);
    }
};
inline double pull(double distance){
    return std::clamp((distance-95.)*4.,0.,3100.);
}
inline double blend(double dt,double rate){
    return 1-std::exp(-dt*rate);
}
}
