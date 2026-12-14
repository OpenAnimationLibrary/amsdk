#pragma once
#include <algorithm>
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
template<class M> void mesh(std::ostream& out,M& m,double ambient=.1) {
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
    out<<" }\ntexture_list { "<<na+1<<",\ntexture { pigment { color rgb <0.65,0.65,0.65> } finish { ambient "<<checked(ambient)<<" } }";
    for(int i=0;i<na;++i){
        const auto& a=m.m_attrlist[i];
        const auto& c=a.m_diffusecolor;
        out<<",\ntexture { pigment { color rgb "<<V{c.m_red,c.m_green,c.m_blue}
           <<" transmit "<<std::clamp(checked(a.m_transparency),0.,1.)
           <<" } finish { ambient "<<checked(ambient)<<" diffuse 0.8 specular "<<std::clamp(checked(a.m_specularintensity),0.,1.)<<" } }";
    }
    for(int pass=0;pass<(smooth?2:1);++pass){
        out<<" }\n"<<(pass?"normal_indices":"face_indices")<<" { "<<count;
        for(int i=0;i<nf;++i){
            auto p=m.m_polyarray[i];
            auto ids=pass?p->m_normalid:p->m_vertexid;
            for(int j=1;j<=(p->IsQuad()?2:1);++j){
                out<<",\n<"<<ids[0]<<','<<ids[j]<<','<<ids[j+1]<<'>';
                if(!pass) out<<", "<<((p->m_attrid>=0 && p->m_attrid<na)?p->m_attrid+1:0);
            }
        }
    }
    out<<" }\n}\n";
}
}
