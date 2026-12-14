// Map files are local to this frame. Only link images produced in its folder.
pov::Maps collectMaps(IEPolyModel& model,const fs::path& folder,std::ostream& out){
    pov::Maps maps;
    std::map<std::pair<int,int>,int> slots;
    std::map<int,std::string> names;
    int used=0;
    maps.faces.resize(model.GetNumFaces());
    for(int i=0;i<model.GetNumFaces();++i){
        auto poly=model.m_polyarray[i];
        if(!poly) throw std::runtime_error("Missing mapped polygon.");
        for(int j=0;j<poly->m_mapnodearray.GetSize();++j){
            auto node=poly->m_mapnodearray[j];
            if(!node || node->m_kind!=IEMapNode::COLORMAP || node->m_mapid_parent!=-1) continue;
            int id=node->m_mapid;
            if(id<0 || id>=model.m_maplist.GetSize()) continue;
            if(!names.count(id)){
                auto& name=names[id];
                auto& item=model.m_maplist[id];
                fs::path file=folder/fs::path(item.m_filename).filename();
                std::error_code ec;
                if(_wcsicmp(file.extension().c_str(),L".bmp")==0 && fs::is_regular_file(file,ec)){
                    auto safe=folder/("color_"+std::to_string(id)+".bmp");
                    if(fs::copy_file(file,safe,fs::copy_options::none,ec))
                        name=folder.filename().string()+"/"+safe.filename().string();
                }
            }
            if(names[id].empty()) continue;
            auto& face=maps.faces[i];
            for(int k=0;k<(poly->IsQuad()?4:3);++k)
                face.corners[k]={node->m_uv[k].x,1.-node->m_uv[k].y};
            auto key=std::make_pair(id,poly->m_attrid);
            if(!slots.count(key)){
                slots[key]=int(maps.slots.size());
                maps.slots.push_back({poly->m_attrid,names[id]});
            }
            face.slot=slots[key];
            ++used;
            break;
        }
    }
    out<<"// A:M baked color maps on "<<used<<" of "<<model.GetNumFaces()<<" polygons. Remaining faces use surface values.\n";
    return maps;
}
