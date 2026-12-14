#pragma once
#include <algorithm>
#include <string>
#include <vector>
#include <type_traits>
#include <cmath>
#include <iomanip>
#include <locale>
#include <ostream>
#include <stdexcept>

namespace pov {
struct V { double x,y,z; };
inline double checked(double x) {
    if (!std::isfinite(x)) throw std::runtime_error("Non-finite scene value.");
    return x;
}
inline std::ostream& operator<<(std::ostream& out,V a) {
    return out << '<' << checked(a.x) << ',' << checked(a.y) << ',' << checked(a.z) << '>';
}
inline V unit(V v) {
    double n=std::hypot(v.x,v.y,v.z);
    if (!(n>1e-10)) throw std::runtime_error("Invalid camera axis.");
    return {v.x/n,v.y/n,v.z/n};
}
inline void camera(std::ostream& out,V eye,V right,V up,V forward,double focal,V bg,bool alpha=false,bool header=true) {
    // A:M screen right is camera-local -X. Preserve the up and view axes.
    right={-right.x,-right.y,-right.z};
    out.imbue(std::locale::classic());
    double d=checked(focal)/35;
    if(d<=0) throw std::runtime_error("Invalid focal length.");
    out << std::setprecision(9) << (header?"#version 3.7;\n":"") << "global_settings { assumed_gamma 1.0 }\n"
        << "background { color rgb " << bg << (alpha?" transmit 1":"") << " }\ncamera { perspective location " << eye
        << " direction " << unit(forward) << "*" << d
        << " right " << unit(right) << " up " << unit(up) << "*(image_height/image_width) }\n";
}
template<class T> V vec(const T& a){return {a.x,a.y,a.z};}
inline double sat(double n){return std::clamp(checked(n),0.,1.);}
struct UV { double u=0,v=0; };
struct MapFace { int slot=-1; UV corners[4]; };
struct Maps {
    struct Slot { int attr; std::string file; };
    std::vector<Slot> slots;
    std::vector<MapFace> faces;
};
template<class A> void surface(std::ostream& out,const A& a,double ambient,bool legacy,const std::string& map={}){
    auto& c=a.m_diffusecolor;
    double tr=sat(a.m_transparency);
    out<<"texture { ";
    if(!map.empty()){
        out<<"uv_mapping pigment { image_map { bmp \""<<map<<"\" interpolate 2 transmit all "<<tr<<" }";
    }else{
        out<<"pigment { color rgb "<<V{c.m_red,c.m_green,c.m_blue}<<" transmit "<<tr;
    }
    out<<" } finish {\n#ifdef (ChorUnlit)\nambient 0 emission 1 diffuse 0 specular 0\n#else\nambient "<<checked(ambient);
    if(legacy) out<<" diffuse 0.8 specular "<<sat(a.m_specularintensity);
    else{
        auto& sc=a.m_specularcolor;
        auto& glow=a.m_ambiancecolor;
        double strength=std::max({sat(sc.m_red),sat(sc.m_green),sat(sc.m_blue)});
        double rough=std::clamp(.003+.16*sat(a.m_specularsize)+.25*sat(a.m_roughness),.003,.45);
        double reflection=sat(a.m_reflectivity),back=sat(a.m_translucency);
        double diffuse=.8*(1-reflection);
        out<<" diffuse "<<diffuse*(1-back);
        if(back>0) out<<","<<diffuse*back;
        out<<" specular "<<sat(a.m_specularintensity)*strength<<" roughness "<<rough;
        if(reflection>0) out<<" reflection { "<<reflection<<" }";
        if(a.m_ambiance>0) out<<" emission "<<V{glow.m_red,glow.m_green,glow.m_blue}<<"*"<<sat(a.m_ambiance);
    }
    out<<"\n#end\n } }";
}
template<class M> void mesh(std::ostream& out,M& m,double ambient=.1,bool legacy=false,const Maps& maps={}) {
    int nv=m.GetNumVerts(), nn=m.GetNumNormals(), nf=m.GetNumFaces(), na=m.m_attrlist.GetSize();
    if(nv<3 || nf<1) throw std::runtime_error("No visible polygons in this frame.");
    bool smooth=nn>0;
    size_t count=0;
    for(int i=0;i<nf;++i){
        auto p=m.m_polyarray[i];
        if(!p) throw std::runtime_error("Missing polygon.");
        int k=p->IsQuad()?4:3;
        count+=k-2;
        for(int j=0;j<k;++j){
            if(p->m_vertexid[j]<0 || p->m_vertexid[j]>=nv) throw std::runtime_error("Invalid vertex index.");
            if(p->m_normalid[j]<0 || p->m_normalid[j]>=nn) smooth=false;
        }
    }
    out<<"mesh2 {\nvertex_vectors { "<<nv;
    for(int i=0;i<nv;++i) out<<",\n"<<vec(m.m_vertexlist[i]);
    if(smooth){
        out<<" }\nnormal_vectors { "<<nn;
        for(int i=0;i<nn;++i) out<<",\n"<<vec(m.m_normallist[i]);
    }
    bool mapped=!maps.slots.empty();
    if(mapped){
        if(maps.faces.size()!=size_t(nf)) throw std::runtime_error("Map face count mismatch.");
        out<<" }\nuv_vectors { "<<size_t(nf)*4;
        for(auto& face:maps.faces) for(auto uv:face.corners)
            out<<",\n<"<<checked(uv.u)<<','<<checked(uv.v)<<'>';
    }
    out<<" }\ntexture_list { "<<na+1+maps.slots.size()<<",\ntexture { pigment { color rgb <0.65,0.65,0.65> } finish {\n#ifdef (ChorUnlit)\nambient 0 emission 1 diffuse 0\n#else\nambient "<<checked(ambient)<<"\n#end\n } }";
    for(int i=0;i<na;++i){
        out<<",\n";
        surface(out,m.m_attrlist[i],ambient,legacy);
    }
    for(auto& slot:maps.slots){
        out<<",\n";
        if(slot.attr>=0 && slot.attr<na) surface(out,m.m_attrlist[slot.attr],ambient,false,slot.file);
        else out<<"texture { uv_mapping pigment { image_map { bmp \""<<slot.file<<"\" interpolate 2 } } finish {\n#ifdef (ChorUnlit)\nambient 0 emission 1 diffuse 0\n#else\nambient "<<ambient<<" diffuse .8\n#end\n } }";
    }
    for(int pass=0;pass<3;++pass){
        if((pass==1 && !smooth)||(pass==2 && !mapped)) continue;
        out<<" }\n"<<(pass==0?"face_indices":pass==1?"normal_indices":"uv_indices")<<" { "<<count;
        for(int i=0;i<nf;++i){
            auto p=m.m_polyarray[i];
            int uv[4]={4*i,4*i+1,4*i+2,4*i+3};
            auto ids=pass==2?uv:pass?p->m_normalid:p->m_vertexid;
            int texture=p->m_attrid>=0 && p->m_attrid<na?p->m_attrid+1:0;
            if(mapped && maps.faces[i].slot>=0) texture=na+1+maps.faces[i].slot;
            for(int j=1;j<=(p->IsQuad()?2:1);++j){
                out<<",\n<"<<ids[0]<<','<<ids[j]<<','<<ids[j+1]<<'>';
                if(!pass) out<<", "<<texture;
            }
        }
    }
    out<<" }\n}\n";
}
}
