// Keep the SDK data separate from the translated texture so we can identify
// which properties survived BuildExportModel. Do not log absolute source paths.
void reportFrame(IEPolyModel& model,const pov::Maps& maps,const fs::path& folder,
                 const batch::Settings& settings,int frame,double ambient){
    std::ofstream o(folder.parent_path()/("materials_"+std::to_string(frame)+".txt"));
    if(!o) return;
    o.imbue(std::locale::classic());
    int nf=model.GetNumFaces(),na=model.m_attrlist.GetSize(),nm=model.m_maplist.GetSize();
    o<<"A:M frame "<<frame<<" | polygons "<<nf<<" | surface records "<<na
     <<" | map files "<<nm<<" | baking "<<(settings.materials>=2?"on":"off")<<"\n";
    std::vector<int> faces(na+1),mapped(na+1);
    std::map<std::tuple<int,int,int>,int> nodes;
    int n=0;
    for(int i=0;i<nf;i++){
        auto p=model.m_polyarray[i];
        if(!p) continue;
        int a=p->m_attrid;
        if(a<0 || a>=na) a=na;
        faces[a]++;
        if(!maps.faces.empty() && maps.faces[i].slot>=0){mapped[a]++;n++;}
        for(int j=0;j<p->m_mapnodearray.GetSize();j++){
            auto m=p->m_mapnodearray[j];
            if(m) nodes[{m->m_mapid,int(m->m_kind),m->m_mapid_parent}]++;
        }
    }
    o<<"UV color applied to "<<n<<" polygons. Surface-only polygons "<<nf-n<<".\n";
    if(!n && settings.materials>=2) o<<"No usable baked color reached POV-Ray. Check the map entries and files below.\n";
    o<<"\nRaw A:M records. Values precede clamping and conversion.\n";
    auto rgb=[&](const auto& c){o<<'('<<c.m_red<<','<<c.m_green<<','<<c.m_blue<<')';};
    for(int i=0;i<na;i++){
        auto& a=model.m_attrlist[i];
        o<<"ID "<<i<<" "<<a.m_name<<" | polygons "<<faces[i]<<" mapped "<<mapped[i]<<" | color ";
        rgb(a.m_diffusecolor);o<<" | specular ";rgb(a.m_specularcolor);
        o<<" strength "<<a.m_specularintensity<<" size "<<a.m_specularsize
         <<" roughness "<<a.m_roughness<<" | transparency "<<a.m_transparency
         <<" translucency "<<a.m_translucency<<" reflection "<<a.m_reflectivity
         <<" refraction "<<a.m_refraction<<" ambiance "<<a.m_ambiance<<"\n";
    }
    o<<"No valid surface ID: "<<faces[na]<<" polygons, "<<mapped[na]<<" mapped.\n";
    o<<"\nMap files (local BMP required for color)\n";
    for(int i=0;i<nm;i++){
        auto& item=model.m_maplist[i];
        auto name=fs::path(item.m_filename).filename();
        std::error_code ec;
        o<<i<<" "<<name.string()<<" "<<item.m_width<<"x"<<item.m_height<<" | ";
        if(_wcsicmp(name.extension().c_str(),L".bmp")) o<<"different format";
        else if(!fs::is_regular_file(folder/name,ec)) o<<"missing in frame folder";
        else if(!fs::is_regular_file(folder/("color_"+std::to_string(i)+".bmp"),ec)) o<<"not selected or copy failed";
        else o<<"linked";
        o<<"\n";
    }
    o<<"\nMap references. Only first usable color with parent -1 is translated.\n";
    const char* kinds[]={"color","transparency","bump","specular size","diffuse","mirror","ambiance","cookie cut","displacement","fractal","specular intensity","next map factor","other","normal"};
    for(auto& [key,count]:nodes){
        auto [id,kind,parent]=key;
        o<<"map "<<id<<" channel "<<(kind>=0&&kind<14?kinds[kind]:"unknown")<<" parent "<<parent<<" count "<<count<<"\n";
    }
    o<<"\nPOV texture list (index 0 is fallback gray)\n";
    for(int i=0;i<na;i++){
        o<<i+1<<" ";pov::surface(o,model.m_attrlist[i],ambient,settings.materials==0);o<<"\n";
    }
    int id=na+1;
    for(auto& slot:maps.slots) o<<id++<<" uses "<<slot.file<<" with surface ID "<<slot.attr<<"\n";
}
