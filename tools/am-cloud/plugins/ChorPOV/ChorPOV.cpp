#include "StdAfx.h"
#include "Scene.h"
#include <filesystem>
#include <fstream>
#include <memory>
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
fs::path choose(HWND owner,bool renderer){
    wchar_t name[MAX_PATH]={};
    OPENFILENAMEW d{};
    d.lStructSize=sizeof(d);
    d.hwndOwner=owner;
    d.lpstrFile=name;
    d.nMaxFile=MAX_PATH;
    d.lpstrFilter=renderer?L"POV-Ray for Windows\0pvengine*.exe\0\0":L"New render folder\0*.*\0\0";
    d.lpstrTitle=renderer?L"Select POV-Ray for Windows (pvengine64.exe)":L"Enter a NEW folder name for the render";
    d.Flags=OFN_EXPLORER|OFN_NOCHANGEDIR|OFN_PATHMUSTEXIST|OFN_HIDEREADONLY;
    if(renderer) d.Flags|=OFN_FILEMUSTEXIST;
    if(renderer?GetOpenFileNameW(&d):GetSaveFileNameW(&d)) return fs::path(name);
    if(CommDlgExtendedError()) throw std::runtime_error("Cannot open file selector.");
    return {};
}
void writeFrame(HChor* chor,std::ostream& out){
    auto t=chor->GetTime();
    chor->CreateFrame(t);
    auto cam=chor->GetChildCamera();
    while(cam && !cam->GetActive()->GetValue(t)) cam=cam->GetNextCameraInChor();
    if(!cam) throw std::runtime_error("This frame needs an active camera.");
    auto mat=cam->GetGlobalMatrix();
    auto eye=pov::vec(mat.GetTranslate());
    pov::camera(out,eye,pov::vec(mat.GetXAxis()),pov::vec(mat.GetYAxis()),
                pov::vec(mat.GetZAxis()),cam->GetFocalLength()->GetValue(t),
                pov::vec(cam->GetBackGroundColor()->GetValue(t)));
    int lights=0;
    for(auto node=chor->GetHeadLightList();node;node=node->GetNextLightListNode()){
        auto lamp=node->GetLight();
        if(!lamp || !lamp->GetActive()->GetValue(t)) continue;
        out<<"light_source { "<<pov::vec(lamp->GetGlobalMatrix().GetTranslate())
           <<" color rgb "<<pov::vec(lamp->GetColor()->GetValue(t))
           <<" * "<<pov::checked(lamp->GetIntensity()->GetValue(t))<<" }\n";
        ++lights;
    }
    if(!lights) out<<"light_source { "<<eye<<" color rgb 1 }\n";
    IEPolyModelParms params(ST_16);
    params.m_ignorevisibility=false;
    params.m_isbuildattrarray=true;
    params.m_isdisplaypercentbar=false;
    std::unique_ptr<IEPolyModel,decltype(&DeleteIEModel)> model(
        chor->BuildExportModel(&params,t,""),&DeleteIEModel);
    if(!model) throw std::runtime_error("A:M failed to tessellate this frame.");
    pov::mesh(out,*model);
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
        fs::path exe;
        if(!index){
            exe=choose(owner,true);
            if(exe.empty()) return TRUE;
        }
        auto dir=choose(owner,false);
        if(dir.empty()) return TRUE;
        if(!fs::create_directory(dir)) throw std::runtime_error("Choose a new folder name. Existing files were left intact.");
        std::ofstream out;
        out.exceptions(std::ios::badbit|std::ios::failbit);
        out.open(dir/L"frame.part");
        writeFrame(static_cast<HChor*>(obj),out);
        out.close();
        fs::rename(dir/L"frame.part",dir/L"frame.pov");
        out.open(dir/L"frame.ini");
        out<<"Input_File_Name=frame.pov\nOutput_File_Name=frame.png\nOutput_File_Type=N\n"
              "Output_To_File=On\nWidth=1280\nHeight=720\nAntialias=On\nDisplay=On\n";
        out.close();
        if(!index) launch(exe,dir);
        else MessageBoxW(owner,dir.c_str(),L"POV-Ray scene exported",MB_OK);
        return TRUE;
    }catch(CException* e){if(e)e->Delete();}
    catch(const std::exception& e){MessageBoxA(owner,e.what(),"ChorPOV",MB_ICONERROR);return FALSE;}
    catch(...){}
    MessageBoxW(owner,L"Unable to export this frame.",L"ChorPOV",MB_ICONERROR);
    return FALSE;
}
