#include "../Source/Eversince/Atlas.h"
#include <cassert>
#include <fstream>
#include <iostream>

int main(){
    std::ifstream input("Tests/heights.csv");
    double x,z,h,maxError=0;char comma;int total=0;
    while(input>>x>>comma>>z>>comma>>h){
        double error=std::abs(Atlas::ground(x,z)-h);
        if(error>1e-6)std::cerr<<x<<" "<<z<<" "<<h<<" "<<Atlas::ground(x,z)<<"\n";
        maxError=std::max(error,maxError);++total;
    }
    std::cerr<<total<<" samples, max error "<<maxError<<" m\n";
    assert(total>1000&&maxError<1e-6);
    Atlas::Society sim;
    int wars=0,annexed=0;
    for(int t=0;t<10000;t++){
        sim.advance();int people=0;
        for(auto s:sim.states){
            assert(s.people>=20&&s.food>=0&&s.food<=120&&s.wealth>=0&&s.wealth<=100&&s.owner>=0&&s.owner<4);
            annexed+=s.years>0;wars+=s.border==Atlas::Treaty::War;people+=s.people;
        }
        assert(people==480);
    }
    assert(wars&&annexed);
    std::cout<<"10000 turns passed\n";
}
