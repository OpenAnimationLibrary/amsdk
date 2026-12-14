struct Job {
    HChor* chor;
    Time original;
    double fps;
    int current,last;
    bool exportOnly;
    batch::Settings settings;
    fs::path exe,dir;
    int mode=0;
    std::vector<int> frames;
    int done=0;
    bool working=false,cancel=false;
    std::exception_ptr failure;
};
batch::Settings saved;
fs::path outputRoot=LR"(F:\povrayrenders)";
void pickEngine(HWND h,Job& j){
    auto exe=chooseEngine(h);
    if(exe.empty()) return;
    if(!renderer::valid(exe)) throw std::runtime_error("Choose the installed POV-Ray pvengine executable.");
    j.exe=exe;
    SetDlgItemTextW(h,ENGINE,exe.c_str());
    if(!renderer::save(exe))
        MessageBoxW(h,L"This renderer can be used now, but Windows could not save it for future sessions.",L"ChorPOV",MB_ICONWARNING);
}
constexpr int sizes[][2]={{0,0},{640,360},{1280,720},{1920,1080},{3840,2160},{720,480},{1024,1024}};
void enableScope(HWND h){
    auto mode=SendDlgItemMessageW(h,SCOPE,CB_GETCURSEL,0,0);
    EnableWindow(GetDlgItem(h,LISTBOX_FRAMES),mode==2);
    EnableWindow(GetDlgItem(h,STEPBOX),mode!=0);
}
void initSettings(HWND h,Job& j){
    auto add=[&](int id,const wchar_t* label){
        SendDlgItemMessageW(h,id,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(label));
    };
    auto select=[&](int id,int i){SendDlgItemMessageW(h,id,CB_SETCURSEL,i,0);};
    auto& s=j.settings;
    add(SCOPE,L"Current frame"); add(SCOPE,L"All frames"); add(SCOPE,L"Specific frames");
    select(SCOPE,0);
    SetDlgItemInt(h,STEPBOX,1,FALSE);
    SetDlgItemInt(h,LISTBOX_FRAMES,j.current,TRUE);
    SendDlgItemMessageW(h,LISTBOX_FRAMES,EM_SETLIMITTEXT,2048,0);
    enableScope(h);
    auto label=L"0 - "+std::to_wstring(j.last)+L"       Current frame  "+std::to_wstring(j.current);
    SetDlgItemTextW(h,SUMMARY,label.c_str());
    add(PRESETS,L"Custom");
    int preset=0;
    for(int i=1;i<7;++i){
        auto name=std::to_wstring(sizes[i][0])+L" x "+std::to_wstring(sizes[i][1]);
        add(PRESETS,name.c_str());
        if(s.width==sizes[i][0] && s.height==sizes[i][1]) preset=i;
    }
    SetDlgItemInt(h,WBOX,s.width,FALSE);
    SetDlgItemInt(h,HBOX,s.height,FALSE);
    select(PRESETS,preset);
    SetDlgItemInt(h,QUALITYBOX,s.quality,FALSE);
    for(auto name:{L"1   Draft",L"4   Low",L"16   Standard",L"64   Fine",L"256   Very fine"}) add(DETAILBOX,name);
    select(DETAILBOX,s.detail);
    for(auto v:{L"Materials: legacy",L"Surface only",L"Bake color: 1024",L"Bake color: 2048",L"Bake color: 4096"}) add(MATERIALMODE,v);
    select(MATERIALMODE,s.materials);
    CheckDlgButton(h,AAFLAG,s.aa);
    CheckDlgButton(h,SHOWFLAG,s.display);
    CheckDlgButton(h,ALPHAFLAG,s.alpha);
    for(auto label:{L"A:M scene lights",L"Legacy point lights",L"Camera light only"}) add(L_MODE,label);
    for(auto label:{L"Scene shadows",L"Force shadows on",L"Force shadows off"}) add(L_SHADOWS,label);
    select(L_MODE,s.lighting);
    select(L_SHADOWS,s.shadows);
    SetDlgItemInt(h,L_GAIN,s.gain,FALSE);
    CheckDlgButton(h,L_REPLACE,s.overrideAmbient);
    SetDlgItemInt(h,L_AMBIENT,s.ambient,FALSE);
    EnableWindow(GetDlgItem(h,L_AMBIENT),s.overrideAmbient);
    SendDlgItemMessageW(h,OUTPUTROOT,EM_SETLIMITTEXT,215,0);
    SetDlgItemTextW(h,OUTPUTROOT,outputRoot.c_str());
    if(j.exportOnly){
        SetDlgItemTextW(h,IDOK,L"Export...");
        EnableWindow(GetDlgItem(h,PICKEXE),FALSE);
        SetDlgItemTextW(h,ENGINE,L"Export only");
    }else SetDlgItemTextW(h,ENGINE,j.exe.empty()?L"Select pvengine64.exe":j.exe.c_str());
}
void acceptSettings(HWND h,Job& j){
    auto read=[&](int id){
        char str[2050]{};
        GetDlgItemTextA(h,id,str,sizeof(str));
        return std::string(str);
    };
    auto& s=j.settings;
    s.materials=int(SendDlgItemMessageW(h,MATERIALMODE,CB_GETCURSEL,0,0));
    s.lighting=int(SendDlgItemMessageW(h,L_MODE,CB_GETCURSEL,0,0));
    s.shadows=int(SendDlgItemMessageW(h,L_SHADOWS,CB_GETCURSEL,0,0));
    s.gain=batch::number(read(L_GAIN),0,1000);
    s.overrideAmbient=IsDlgButtonChecked(h,L_REPLACE)==BST_CHECKED;
    if(s.overrideAmbient) s.ambient=batch::number(read(L_AMBIENT),0,100);
    s.width=batch::number(read(WBOX),1,16384);
    s.height=batch::number(read(HBOX),1,16384);
    s.quality=batch::number(read(QUALITYBOX),0,11);
    s.detail=int(SendDlgItemMessageW(h,DETAILBOX,CB_GETCURSEL,0,0));
    if(s.detail<0 || s.detail>4) throw std::runtime_error("Select patch detail.");
    s.aa=IsDlgButtonChecked(h,AAFLAG)==BST_CHECKED;
    s.display=IsDlgButtonChecked(h,SHOWFLAG)==BST_CHECKED;
    s.alpha=IsDlgButtonChecked(h,ALPHAFLAG)==BST_CHECKED;
    j.mode=int(SendDlgItemMessageW(h,SCOPE,CB_GETCURSEL,0,0));
    if(!j.mode) j.frames={j.current};
    else j.frames=batch::frames(j.mode==1?"0-"+std::to_string(j.last):read(LISTBOX_FRAMES),
                                j.last,batch::number(read(STEPBOX),1,1000000));
    if(!j.exportOnly && !renderer::valid(j.exe)){
        pickEngine(h,j);
        if(!renderer::valid(j.exe)) return;
    }
    if(j.frames.size()>1){
        auto info=L"Prepare "+std::to_wstring(j.frames.size())+L" scenes, one per selected frame?\n\n"
            L"Each scene stores a full mesh. Check available disk space before continuing.";
        if(MessageBoxW(h,info.c_str(),L"ChorPOV sequence",MB_OKCANCEL|MB_ICONINFORMATION)!=IDOK) return;
    }
    wchar_t folder[216]{};
    GetDlgItemTextW(h,OUTPUTROOT,folder,216);
    auto now=std::time(nullptr);
    std::tm local{};
    if(localtime_s(&local,&now)) throw std::runtime_error("Cannot read the local time.");
    j.dir=output::allocate(folder,output::stamp(local));
    outputRoot=folder;
    saved=s;
    EndDialog(h,IDOK);
}
INT_PTR CALLBACK options(HWND h,UINT msg,WPARAM w,LPARAM l){
    try{
        if(msg==WM_INITDIALOG){
            SetWindowLongPtrW(h,DWLP_USER,l);
            initSettings(h,*reinterpret_cast<Job*>(l));
            return TRUE;
        }
        if(msg==WM_CLOSE){EndDialog(h,IDCANCEL);return TRUE;}
        if(msg!=WM_COMMAND) return FALSE;
        auto& j=*reinterpret_cast<Job*>(GetWindowLongPtrW(h,DWLP_USER));
        int id=LOWORD(w);
        if(id==IDCANCEL) EndDialog(h,IDCANCEL);
        else if(id==IDOK) acceptSettings(h,j);
        else if(id==L_REPLACE) EnableWindow(GetDlgItem(h,L_AMBIENT),IsDlgButtonChecked(h,L_REPLACE)==BST_CHECKED);
        else if(id==PICKEXE){
            pickEngine(h,j);
        }else if(id==SCOPE && HIWORD(w)==CBN_SELCHANGE) enableScope(h);
        else if(id==PRESETS && HIWORD(w)==CBN_SELCHANGE){
            int k=int(SendDlgItemMessageW(h,id,CB_GETCURSEL,0,0));
            if(k>0 && k<7){
                SetDlgItemInt(h,WBOX,sizes[k][0],FALSE);
                SetDlgItemInt(h,HBOX,sizes[k][1],FALSE);
                SendDlgItemMessageW(h,PRESETS,CB_SETCURSEL,k,0);
            }
        }else if((id==WBOX || id==HBOX) && HIWORD(w)==EN_CHANGE)
            SendDlgItemMessageW(h,PRESETS,CB_SETCURSEL,0,0);
        else return FALSE;
        return TRUE;
    }catch(const std::exception& e){
        MessageBoxA(h,e.what(),"ChorPOV settings",MB_ICONWARNING);
        if(msg==WM_INITDIALOG) EndDialog(h,IDCANCEL);
    }catch(...){EndDialog(h,IDCANCEL);}
    return TRUE;
}
