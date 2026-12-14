#include "StdAfx.h"
#include "Lighting.h"
#include "Plan.h"
#include "Renderer.h"
#include "Output.h"
#include "ids.h"
#include <filesystem>
#include <fstream>
#include <memory>
#include <map>
#include <tuple>
#include "IEModel.h"
#include "Matrix34.h"
#include "SDK/HChor.h"
#include "SDK/HCamera.h"
#include "SDK/HLight.h"

CPluginApp theApp;
namespace fs=std::filesystem;
namespace {
bool busy=false;
struct Guard { Guard(){busy=true;} ~Guard(){busy=false;} };
fs::path chooseEngine(HWND owner){
    wchar_t name[MAX_PATH]={};
    OPENFILENAMEW d{};
    d.lStructSize=sizeof(d);
    d.hwndOwner=owner;
    d.lpstrFile=name;
    d.nMaxFile=MAX_PATH;
    d.lpstrFilter=L"POV-Ray for Windows\0pvengine*.exe\0\0";
    d.lpstrTitle=L"Select POV-Ray for Windows (pvengine64.exe)";
    d.Flags=OFN_EXPLORER|OFN_NOCHANGEDIR|OFN_PATHMUSTEXIST|OFN_HIDEREADONLY|OFN_FILEMUSTEXIST;
    if(GetOpenFileNameW(&d)) return fs::path(name);
    if(CommDlgExtendedError()) throw std::runtime_error("Cannot open file selector.");
    return {};
}
#include "Dialog.inl"
#include "Lights.inl"
#include "ModelMaps.inl"
#include "Report.inl"
void writeFrame(HChor* chor,std::ostream& out,const batch::Settings& settings,bool header,const fs::path& folder,int frame){
    auto t=chor->GetTime();
    chor->CreateFrame(t);
    auto cam=chor->GetChildCamera();
    while(cam && !cam->GetActive()->GetValue(t)) cam=cam->GetNextCameraInChor();
    if(!cam) throw std::runtime_error("This frame needs an active camera.");
    auto mat=cam->GetGlobalMatrix();
    auto eye=pov::vec(mat.GetTranslate());
    pov::camera(out,eye,pov::vec(mat.GetXAxis()),pov::vec(mat.GetYAxis()),
                pov::vec(mat.GetZAxis()),cam->GetFocalLength()->GetValue(t),
                pov::vec(cam->GetBackGroundColor()->GetValue(t)),settings.alpha,header);
    double ambient=lightsForFrame(out,chor,cam,t,eye,settings);
    constexpr SubType levels[]={ST_1,ST_4,ST_16,ST_64,ST_256};
    IEPolyModelParms params(levels[settings.detail]);
    params.m_ignorevisibility=false;
    params.m_isbuildattrarray=true;
    params.m_isdisplaypercentbar=false;
    std::string mapPath;
    if(settings.materials>=2){
        fs::create_directory(folder);
        mapPath=(folder/"bake.bmp").string();
        if(mapPath.size()>=IEMap::FILENAMESIZE || fs::path(mapPath)!=folder/"bake.bmp")
            throw std::runtime_error("Choose a shorter ANSI-compatible path or Surface only.");
        params.m_isbuildmodelmap=true;
        params.m_isbuildmaparray=true;
        params.m_minmodelmapsize=ML_64;
        params.m_maxmodelmapsize=settings.materials==2?ML_1024:settings.materials==3?ML_2048:ML_4096;
        params.m_minmodelmapsizeint=64;
        params.m_maxmodelmapsizeint=1024<<(settings.materials-2);
    }
    std::unique_ptr<IEPolyModel,decltype(&DeleteIEModel)> model(
        chor->BuildExportModel(&params,t,mapPath.c_str()),&DeleteIEModel);
    if(!model) throw std::runtime_error("A:M failed to tessellate this frame.");
    auto maps=mapPath.empty()?pov::Maps{}:collectMaps(*model,folder,out);
    pov::mesh(out,*model,ambient,settings.materials==0,maps);
    try {reportFrame(*model,maps,folder,settings,frame,ambient);}
    catch(const std::exception&){out<<"// Material report incomplete.\n";}
}
void launch(const fs::path& exe,const fs::path& dir){
    std::wstring line=L"\""+exe.wstring()+L"\" /RENDER \""+(dir/L"frame.ini").wstring()+L"\"";
    STARTUPINFOW si{}; si.cb=sizeof(si);
    PROCESS_INFORMATION pi{};
    if(!CreateProcessW(exe.c_str(),line.data(),nullptr,nullptr,FALSE,0,nullptr,dir.c_str(),&si,&pi))
        throw std::runtime_error("Scene saved. Could not launch POV-Ray. Open frame.ini manually.");
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
}
#include "Sequence.inl"
}
extern "C" __declspec(dllexport) BOOL HxtLoadCommandEntry(std::uint32_t index,ObjectType& type){
    if(index>1) return FALSE;
    type=HOT_CHOR;
    return TRUE;
}
extern "C" __declspec(dllexport) BOOL HxtOnAddCommandMenu(HTreeObject* obj,std::uint32_t index,String& name,MenuCategory& cat,BOOL& disabled){
    AFX_MANAGE_STATE(AfxGetStaticModuleState());
    if(index>1 || !obj) return FALSE;
    try{
        CString label(index?"POV-Ray Scene...":"Render with POV-Ray...");
        name=label;
        cat=index?MC_EXPORT:MC_WIZARD;
        disabled=busy || IsInNetRender();
        return TRUE;
    }catch(CException* e){if(e)e->Delete();}catch(...){}
    return FALSE;
}
extern "C" __declspec(dllexport) BOOL HxtOnCommand(HTreeObject* obj,std::uint32_t index){
    AFX_MANAGE_STATE(AfxGetStaticModuleState());
    if(index>1 || !obj || busy || IsInNetRender()) return FALSE;
    Guard guard;
    HWND owner=GetMainApplicationWnd();
    try{
        auto chor=static_cast<HChor*>(obj);
        auto project=GetHProject();
        if(!project || !chor->GetTotalTime()) throw std::runtime_error("Open a choreography first.");
        double fps=project->GetFPS();
        if(!std::isfinite(fps) || fps<=0) throw std::runtime_error("Invalid project frame rate.");
        auto now=chor->GetTime();
        Job job{chor,now,fps,now.GetFrameInt(fps),std::max(0,chor->GetTotalTime()->GetValue().GetFrameInt(fps)),
                index!=0,saved,index?fs::path{}:renderer::read()};
        return run(job,owner);
    }catch(CException* e){if(e)e->Delete();}
    catch(const std::exception& e){MessageBoxA(owner,e.what(),"ChorPOV",MB_ICONERROR);return FALSE;}
    catch(...){}
    MessageBoxW(owner,L"Unable to export this frame.",L"ChorPOV",MB_ICONERROR);
    return FALSE;
}
