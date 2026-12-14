template<class Writer> void publish(const fs::path& file,Writer fn){
    auto temp=file;
    temp+=L".part";
    std::ofstream out;
    out.exceptions(std::ios::badbit|std::ios::failbit);
    out.open(temp);
    fn(out);
    out.close();
    fs::rename(temp,file);
}
void finishJob(Job& j){
    int count=int(j.frames.size());
    if(count>1) publish(j.dir/L"frame.pov",batch::driver);
    publish(j.dir/L"frames.csv",[&](std::ostream& o){
        o<<"Sequence,AM_Frame,Scene\n";
        for(int i=0;i<count;++i)
            o<<i+1<<','<<j.frames[i]<<','<<batch::scene(i+1,count)<<'\n';
    });
    publish(j.dir/L"unlit.ini",[&](std::ostream& o){
        batch::ini(o,j.settings,count,"unlit");
        o<<"Declare=ChorUnlit=1\n";
    });
    publish(j.dir/L"frame.ini",[&](std::ostream& o){batch::ini(o,j.settings,count,j.dir.filename().string());});
}
INT_PTR CALLBACK progress(HWND h,UINT msg,WPARAM w,LPARAM l){
    if(msg==WM_INITDIALOG){
        SetWindowLongPtrW(h,DWLP_USER,l);
        if(!SetTimer(h,1,15,nullptr)) EndDialog(h,IDABORT);
        return TRUE;
    }
    auto p=reinterpret_cast<Job*>(GetWindowLongPtrW(h,DWLP_USER));
    if(!p) return FALSE;
    auto& j=*p;
    if(msg==WM_CLOSE || (msg==WM_COMMAND && LOWORD(w)==IDCANCEL)){
        j.cancel=true;
        if(!j.working) {KillTimer(h,1);EndDialog(h,IDCANCEL);}
        return TRUE;
    }
    if(msg!=WM_TIMER || w!=1 || j.working || j.cancel) return FALSE;
    KillTimer(h,1);
    j.working=true;
    try{
        int count=int(j.frames.size()),frame=j.frames.at(j.done);
        auto status=L"Scene "+std::to_wstring(j.done+1)+L" of "+std::to_wstring(count)
                    +L"     |     A:M frame "+std::to_wstring(frame);
        SetDlgItemTextW(h,STATUSBOX,status.c_str());
        UpdateWindow(GetDlgItem(h,STATUSBOX));
        if(j.mode) j.chor->SetTime(Time(double(frame),j.fps));
        publish(j.dir/batch::scene(j.done+1,count),[&](std::ostream& o){
            writeFrame(j.chor,o,j.settings,count==1,j.dir/("maps_"+std::to_string(j.done+1)),frame);
        });
        ++j.done;
        j.working=false;
        if(j.cancel) EndDialog(h,IDCANCEL);
        else if(j.done==count) EndDialog(h,IDOK);
        else if(!SetTimer(h,1,15,nullptr)) EndDialog(h,IDABORT);
    }catch(...){
        j.failure=std::current_exception();
        EndDialog(h,IDABORT);
    }
    return TRUE;
}
BOOL run(Job& j,HWND owner){
    auto instance=AfxGetInstanceHandle();
    auto arg=reinterpret_cast<LPARAM>(&j);
    auto choice=DialogBoxParamW(instance,MAKEINTRESOURCEW(SETTINGS),owner,options,arg);
    if(choice==IDCANCEL) return TRUE;
    if(choice!=IDOK) throw std::runtime_error("Cannot open ChorPOV settings.");
    auto result=DialogBoxParamW(instance,MAKEINTRESOURCEW(PROGRESS),owner,progress,arg);
    if(j.mode){
        j.chor->SetTime(j.original);
        j.chor->CreateFrame(j.original);
    }
    if(j.failure) std::rethrow_exception(j.failure);
    if(result==IDCANCEL){
        MessageBoxW(owner,L"Cancelled. Partial scene files remain in the new folder. No render was started.",L"ChorPOV",MB_OK);
        return TRUE;
    }
    if(result!=IDOK) throw std::runtime_error("Unable to complete the sequence.");
    finishJob(j);
    if(!j.exportOnly) launch(j.exe,j.dir);
    else MessageBoxW(owner,j.dir.c_str(),L"POV-Ray export complete",MB_OK);
    return TRUE;
}
