#pragma once
#include <filesystem>
#include <cwchar>
namespace renderer {
namespace fs=std::filesystem;
inline constexpr wchar_t key[]=L"Software\\OpenAnimationLibrary\\ChorPOV";
inline bool valid(const fs::path& path){
    std::error_code ec;
    auto name=path.filename().wstring();
    return path.is_absolute() && _wcsnicmp(name.c_str(),L"pvengine",8)==0
        && _wcsicmp(path.extension().c_str(),L".exe")==0 && fs::is_regular_file(path,ec);
}
inline fs::path read(const wchar_t* subkey=key){
    wchar_t value[MAX_PATH]{};
    DWORD bytes=sizeof(value);
    if(RegGetValueW(HKEY_CURRENT_USER,subkey,L"Renderer",RRF_RT_REG_SZ,
                    nullptr,value,&bytes)!=ERROR_SUCCESS) return {};
    fs::path path(value);
    return valid(path)?path:fs::path{};
}
inline bool save(const fs::path& path,const wchar_t* subkey=key){
    if(!valid(path) || path.native().size()>=MAX_PATH) return false;
    return RegSetKeyValueW(HKEY_CURRENT_USER,subkey,L"Renderer",REG_SZ,
        path.c_str(),DWORD((path.native().size()+1)*sizeof(wchar_t)))==ERROR_SUCCESS;
}
}
