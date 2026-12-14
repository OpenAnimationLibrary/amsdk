// SDK VuePython exporter uses Type 0/1/2 for bulb/sun/spot.
// Use exact property names and verify the SDK object type before each cast.
struct LampInfo {
    int kind=-1;
    double angle=-1;
    void inspect(HTreeObject* obj,Time t){
        if(!obj) return;
        for(int i=0;auto prop=obj->GetPropertyAt(i);++i){
            auto info=prop->GetPropertyInfo();
            if(!info) continue;
            auto name=info->GetMatchName();
            const char* key=name.Get();
            if(!key) continue;
            auto tag=prop->GetObjectType();
            if(kind<0 && !_stricmp(key,"Type")){
                if(tag==HOT_TYPE) kind=int(static_cast<HTypeProperty*>(prop)->GetValue(t));
                if(tag==HOT_INTEGER) kind=static_cast<HIntProperty*>(prop)->GetValue(t);
            }
            if(angle<0 && !_stricmp(key,"ConeAngle") && tag==HOT_FLOAT){
                double v=static_cast<HFloatProperty*>(prop)->GetValue(t);
                double factor=static_cast<HFloatPropertyInfo*>(info)->GetFactorValue();
                if(factor>0 && std::isfinite(v*factor)) angle=v*factor*.5;
            }
        }
    }
};
double lightsForFrame(std::ostream& out,HChor* chor,HCamera* cam,Time t,pov::V eye,const batch::Settings& s){
    const bool match=s.lighting==0;
    double ambient=s.lighting==1?.1:0.;
    if(match) if(auto a=cam->GetGlobalAmbiance()) ambient=pov::checked(a->GetValue(t));
    if(s.overrideAmbient) ambient=s.ambient*.01;
    out<<"// ChorPOV lighting mode "<<s.lighting<<", ambient "<<ambient<<"\n";
    int count=0;
    if(s.lighting!=2){
        for(auto node=chor->GetHeadLightList();node;node=node->GetNextLightListNode()){
            auto lamp=node->GetLight();
            if(!lamp || !lamp->GetActive()->GetValue(t)) continue;
            auto mat=lamp->GetGlobalMatrix();
            pov::Lamp src{pov::vec(mat.GetTranslate()),pov::vec(mat.GetZAxis()),
                          pov::vec(lamp->GetColor()->GetValue(t)),lamp->GetIntensity()->GetValue(t)};
            if(match){
                LampInfo info;
                info.inspect(lamp,t);
                if(info.kind<0 || (info.kind==2 && info.angle<0)) info.inspect(lamp->GetCache(),t);
                src.type=info.kind;
                if(info.angle>=0) src.halfAngle=info.angle;
                out<<"// Light "<<count+1<<" type "<<info.kind;
                if(info.kind<0 || info.kind>2) out<<" (unknown, using point)";
                if(info.kind==2 && info.angle<0) out<<" (using default 60 degree cone)";
                out<<"\n";
                if(auto shadows=lamp->GetCastShadows()) src.shadows=shadows->GetValue(t)!=FALSE;
                auto diffuse=lamp->GetDiffuse();
                auto spec=lamp->GetSpecular();
                bool d=!diffuse || diffuse->GetValue(t);
                bool h=!spec || spec->GetValue(t);
                if(!d && !h){out<<"// Both contributions disabled\n";continue;}
                if(d!=h) out<<"// Per-light diffuse/specular split approximated\n";
            }
            if(s.shadows) src.shadows=s.shadows==1;
            pov::light(out,src,s.gain*.01);
            ++count;
        }
    }
    if(s.lighting==2 || (s.lighting==1 && !count))
        pov::light(out,{eye,{0,0,1},{1,1,1},1,0,s.shadows!=2},s.gain*.01);
    return ambient;
}
