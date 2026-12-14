#pragma once
#include <filesystem>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <ctime>
namespace output {
namespace fs=std::filesystem;
inline std::string stamp(const std::tm& local){
    std::ostringstream text;
    text.imbue(std::locale::classic());
    text<<std::put_time(&local,"%Y-%m-%d_%H-%M-%S");
    return text.str();
}
inline fs::path allocate(const fs::path& root,const std::string& name){
    if(!root.is_absolute()) throw std::runtime_error("Enter an absolute output folder including its drive.");
    std::error_code ec;
    fs::create_directories(root,ec);
    if(ec) throw std::runtime_error("Cannot create the output folder. Check the drive and write permissions or change the folder.");
    for(int i=0;i<1000;++i){
        auto path=root/(i?name+"_"+std::to_string(i+1):name);
        if(fs::create_directory(path,ec)) return path;
        if(ec && ec!=std::errc::file_exists) break;
    }
    throw std::runtime_error("Cannot create a new timestamped folder. Choose another output folder.");
}
}
