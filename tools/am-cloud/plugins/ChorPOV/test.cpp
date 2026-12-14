#include "Lighting.h"
#include "Plan.h"
#include "Output.h"
#include <fstream>
#include <sstream>
#include <cassert>
#include <iostream>
struct Face {
    int m_vertexid[4]={0,1,2,3},m_normalid[4]={0,0,0,0},m_attrid=0;
    bool IsQuad(){return m_vertexid[3]!=0;}
};
struct Material {
    struct {float m_red=1,m_green=0,m_blue=0;} m_diffusecolor;
    struct RGB {double m_red=1,m_green=1,m_blue=1;} m_specularcolor,m_ambiancecolor;
    double m_transparency=0,m_specularintensity=.25,m_specularsize=.1,m_roughness=0;
    double m_reflectivity=0,m_translucency=0,m_ambiance=0;
};
struct Model {
    Face face;
    Face* m_polyarray[1]={&face};
    pov::V m_vertexlist[4]={{-1,-1,0},{1,-1,0},{1,1,0},{-1,1,0}},m_normallist[1]={{0,0,-1}};
    struct {Material a;int GetSize(){return 1;} Material operator[](int){return a;}} m_attrlist;
    int GetNumVerts(){return 4;}
    int GetNumNormals(){return 1;}
    int GetNumFaces(){return 1;}
};
int main(int argc,char**){
    using batch::frames;
    assert(frames("0, 5, 12-18, 5",18,2)==std::vector<int>({0,5,12,14,16,18}));
    assert(frames("0-0",0,1)==std::vector<int>({0}));
    assert(frames("9, 1-4, 2",9,1)==std::vector<int>({1,2,3,4,9}));
    for(auto bad:{"","1-","-1","3-1","1,","1,,3","10","2a","999999999999"}){
        try{frames(bad,9,1);return 3;}catch(const std::runtime_error&){}
    }
    try{frames("0-2",2,0);return 4;}catch(const std::runtime_error&){}
    std::ostringstream single,multi;
    batch::Settings s;
    batch::ini(single,s,1);
    assert(single.str().find("Initial_Frame")==std::string::npos);
    s.alpha=true;
    batch::ini(multi,s,12);
    assert(multi.str().find("Output_Alpha=On\nInitial_Frame=1\nFinal_Frame=12")!=std::string::npos);
    assert(batch::scene(1,1)=="frame.pov" && batch::scene(12,12)=="shot12.inc");
    std::tm date{};
    date.tm_year=126;date.tm_mon=11;date.tm_mday=14;
    date.tm_hour=8;date.tm_min=1;date.tm_sec=5;
    auto tag=output::stamp(date);
    assert(tag=="2026-12-14_08-01-05");
    std::ostringstream still; batch::ini(still,s,1,tag);
    assert(still.str().find("Output_File_Name=2026-12-14_08-01-05.png")!=std::string::npos);
    if(argc>1){
        auto root=std::filesystem::absolute("test-output");
        assert(output::allocate(root,tag).filename()==tag);
        assert(output::allocate(root,tag).filename()==tag+"_2");
    }
    Model m;
    if(argc>1){
        for(int k=0;k<8;k++){
            Model sample;
            auto& a=sample.m_attrlist.a;
            a.m_specularintensity=0;
            pov::Maps maps;
            std::ofstream o("mat"+std::to_string(k)+".pov");
            pov::camera(o,{0,0,-5},{1,0,0},{0,1,0},{0,0,1},35,{0,0,1});
            if(k!=5) o<<"light_source { <0,0,-5> color rgb 1 }\n";
            if(k==0 || k==7){
                maps.slots.push_back({0,"ramp.bmp"});
                maps.faces.resize(1);
                auto& f=maps.faces[0];
                f.slot=0;
                f.corners[0]={0,0};f.corners[1]={1,0};f.corners[2]={1,1};f.corners[3]={0,1};
            }
            if(k==2 || k==7) a.m_transparency=.5;
            if(k==3) a.m_specularintensity=.9;
            if(k==4) a.m_reflectivity=.85;
            if(k==5) a.m_ambiance=.5;
            if(k==6) a.m_translucency=.3;
            pov::mesh(o,sample,0.,false,maps);
        }
    }
    if(argc>1){
        for(int k=0;k<7;k++){
            std::ofstream o("light"+std::to_string(k)+".pov");
            pov::camera(o,{0,0,-5},{1,0,0},{0,1,0},{0,0,1},35,{0,0,0});
            pov::Lamp l{{0,0,-4},{0,0,1},{1,.1,.05},1};
            if(k==1) l.type=1;
            if(k==2){l.type=2;l.halfAngle=12;}
            if(k==3 || k==4){
                l.position.x=2;
                l.shadows=k==3;
                o<<"sphere { <1,0,-2>,.3 pigment { rgb 0 } }\n";
            }
            if(k!=6) pov::light(o,l,k==5?.25:1.);
            o<<"plane { -z,0 pigment { rgb 1 } finish { diffuse .8 ambient "<<(k==6?.35:0)<<" } }\n";
        }
        s.width=160; s.height=90; s.display=false;
        std::ofstream job("frame.ini"),driver("frame.pov");
        batch::ini(job,s,3,tag);
        batch::driver(driver);
        for(int i=1;i<=3;++i){
            std::ofstream shot(batch::scene(i,3));
            pov::camera(shot,{double(2-i)*.5,0,-5},{1,0,0},{0,1,0},{0,0,1},35,{.1,.1,.1},true,false);
            shot<<"light_source { <0,2,-4> color rgb 1 }\n";
            pov::mesh(shot,m);
            // Positive camera-local X and Y should be upper left.
            shot<<"sphere { <1.5,1.1,0>, 0.14 pigment { rgb <0,1,0> } finish { emission 1 diffuse 0 } }\n";
        }
    }
    std::ostringstream out;
    pov::camera(out,{0,0,-5},{1,0,0},{0,1,0},{0,0,1},35,{.1,.1,.1});
    out<<"light_source { <0,2,-4> color rgb 1 }\n";
    pov::mesh(out,m);
    assert(out.str().find("face_indices { 2,\n<0,1,2>, 1,\n<0,2,3>, 1")!=std::string::npos);
    assert(out.str().find("normal_indices { 2")!=std::string::npos);
    std::cout<<out.str();
    m.face.m_vertexid[3]=0;
    m.face.m_normalid[0]=-1;
    m.face.m_attrid=-1;
    out.str("");
    pov::mesh(out,m);
    assert(out.str().find("face_indices { 1,\n<0,1,2>, 0")!=std::string::npos);
    assert(out.str().find("normal_indices")==std::string::npos);
    m.face.m_vertexid[0]=5;
    try{pov::mesh(out,m);return 1;}catch(const std::runtime_error&){}
    try{pov::checked(NAN);return 2;}catch(const std::runtime_error&){}
}
