#pragma once
#include "Scene.h"
namespace pov {
struct Lamp {
    V position,axis,color;
    double power;
    int type=0;
    bool shadows=true;
    double halfAngle=30;
};
inline void light(std::ostream& o,const Lamp& lamp,double scale){
    o<<"light_source { "<<lamp.position<<" color rgb "<<lamp.color
     <<" * "<<checked(lamp.power*scale);
    if(lamp.type==1 || lamp.type==2){
        auto d=unit(lamp.axis);
        auto p=lamp.position;
        V target{p.x+d.x,p.y+d.y,p.z+d.z};
        if(lamp.type==1) o<<" parallel";
        else{
            double outer=std::clamp(checked(lamp.halfAngle),0.01,89.99);
            o<<" spotlight radius "<<outer*.8<<" falloff "<<outer<<" tightness 0";
        }
        o<<" point_at "<<target;
    }
    if(!lamp.shadows) o<<" shadowless";
    o<<" }\n";
}
}
