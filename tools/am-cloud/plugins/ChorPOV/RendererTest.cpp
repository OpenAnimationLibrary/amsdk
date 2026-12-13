#define NOMINMAX
#include <windows.h>
#include "Renderer.h"
#include <fstream>
#include <cassert>
int wmain(int argc,wchar_t** argv){
    assert(argc==2);
    namespace fs=std::filesystem;
    constexpr auto testKey=L"Software\\OpenAnimationLibrary\\ChorPOV-CI";
    auto path=fs::current_path()/L"POV Ray \u00e9"/L"pvengine64.exe";
    if(argv[1][0]==L'w'){
        fs::create_directories(path.parent_path());
        std::ofstream(path).put('x');
        assert(renderer::save(path,testKey));
    }else{
        assert(renderer::read(testKey)==path);
        fs::remove(path);
        assert(renderer::read(testKey).empty());
        RegDeleteKeyW(HKEY_CURRENT_USER,testKey);
    }
}
