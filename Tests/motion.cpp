#include "../Source/Eversince/Motion.h"
#include <cassert>
int main(){
    using namespace Motion;
    for(double dt:{.003,.016,.047,.19,.95}){
        for(int i=0;i<Count;i++){
            Action a;
            a.gear=Gear(i);
            assert(a.start() && !a.start());
            int hits=0;
            for(int j=0;j<1000 && a.active;j++){
                assert(a.weight()>=0 && a.weight()<=1.00001);
                hits+=a.tick(dt);
            }
            assert(hits==1 && !a.active);
        }
    }
    Action a;
    a.gear=Rifle;
    for(int i=0;i<4;i++){assert(a.start());assert(a.tick(.45));}
    assert(a.loading && !a.start() && !a.charges);
    a.cancel();
    assert(a.start() && a.loading && !a.tick(1.4) && a.charges==4);
    assert(pull(90)==0 && pull(300)<pull(900) && pull(6000)==3100);
    assert(std::abs(1-blend(.1,10)-std::pow(1-blend(.01,10),10))<1e-8);
}
