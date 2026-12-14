#pragma once
#include <algorithm>
#include <charconv>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>
namespace batch {
struct Settings {
    int materials=2;
    int lighting=0,shadows=0,gain=100,ambient=10;
    bool overrideAmbient=false;
    int width=1280,height=720,quality=9,detail=2;
    bool aa=true,display=true,alpha=false;
};
inline int number(std::string_view s,int low,int high){
    while(!s.empty() && s.front()==' ') s.remove_prefix(1);
    while(!s.empty() && s.back()==' ') s.remove_suffix(1);
    int n=0;
    auto r=std::from_chars(s.data(),s.data()+s.size(),n);
    if(r.ec!=std::errc{} || r.ptr!=s.data()+s.size() || n<low || n>high)
        throw std::runtime_error("Expected a whole number from "+std::to_string(low)+" to "+std::to_string(high)+".");
    return n;
}
inline std::vector<int> frames(std::string_view spec,int last,int step){
    if(step<1) throw std::runtime_error("Step must be positive.");
    std::set<int> result;
    for(;;){
        auto comma=spec.find(',');
        auto item=spec.substr(0,comma);
        auto dash=item.find('-');
        int a=number(item.substr(0,dash),0,last);
        int b=dash==item.npos?a:number(item.substr(dash+1),0,last);
        if(b<a) throw std::runtime_error("Use ascending ranges, for example 6-12.");
        for(long long i=a;i<=b;i+=step){
            result.insert(int(i));
            if(result.size()>100000) throw std::runtime_error("Split this job into batches of at most 100000 frames.");
        }
        if(comma==spec.npos) break;
        spec.remove_prefix(comma+1);
    }
    return {result.begin(),result.end()};
}
inline std::string scene(int i,int count){
    return count==1?"frame.pov":"shot"+std::to_string(i)+".inc";
}
inline void ini(std::ostream& o,const Settings& s,int count,const std::string& name="frame"){
    o<<"Input_File_Name=frame.pov\nOutput_File_Name="<<name<<(count>1?"_":"")<<".png\nOutput_File_Type=N\nOutput_To_File=On\n"
     <<"Width="<<s.width<<"\nHeight="<<s.height<<"\nQuality="<<s.quality
     <<"\nAntialias="<<(s.aa?"On":"Off")<<"\nDisplay="<<(s.display?"On":"Off")
     <<"\nOutput_Alpha="<<(s.alpha?"On":"Off")<<"\n";
    if(count>1) o<<"Initial_Frame=1\nFinal_Frame="<<count<<"\n";
}
inline void driver(std::ostream& o){
    o<<"#version 3.7;\n#include concat(\"shot\", str(frame_number,0,0), \".inc\")\n";
}
}
