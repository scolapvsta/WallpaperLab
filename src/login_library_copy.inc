// Copy only this project's visual preferences. Desktop state is never modified.
json copyLibrarySettings(json d,const Item& item,const json& libraryProfiles){
    d=validate(d);if(!supported(item)||sourceFor(d)!=item.path)throw std::invalid_argument("Select a login wallpaper first");
    auto original=libraryProfiles.value(item.path,json::object());if(!original.is_object())throw std::invalid_argument("Invalid wallpaper profile");
    auto clean=validate(defaults());auto profile=imageProfile(clean);auto position=wallpaperPosition(libraryProfiles,item.path);
    for(auto key:{"x","y","zoom"})profile[key]=position[key];
    auto image=original.value("image",json::object());for(auto& [key,value]:profile.items())if(key!="x"&&key!="y"&&key!="zoom"&&image.contains(key))value=image[key];
    // The desktop renderer fills each output; its X/Y/zoom express the crop.
    profile["crop"]=1.;
    if(d["mode"]=="single")d["output_profiles"][d["output"].get<std::string>()][item.path]=profile;
    else d["profiles"][item.path]=profile;
    if(d["mode"]=="single"){
        const auto output=d["output"].get<std::string>();
        for(auto key:{"render_limits","render_ratios"}){
            auto& profile=d["resolutions"][item.path];
            if(!profile.is_object())profile=json::object();
            if(profile.contains(key))profile[key].erase(output);
            if(original.contains(key)&&original[key].contains(output))profile[key][output]=original.at(key).at(output);
        }
    }else{
        d["resolutions"].erase(item.path);
        for(auto key:{"render_limits","render_ratios"})if(original.contains(key))
            d["resolutions"][item.path][key]=original.at(key);
    }
    d["variants"].erase(item.path);
    if(original.contains("variant"))for(auto& v:item.variants)if(original["variant"].value("property",std::string())==v.property&&original["variant"].value("value",std::string())==v.value){d["variants"][item.path]={{"property",v.property},{"value",v.value}};break;}
    json properties=json::object();auto overrides=original.value("properties",json::object());
    for(auto& [key,value]:overrides.items())if(item.properties.contains(key)){try{properties[key]=validateProperty(item.properties.at(key),value);}catch(...){/* Match the main renderer's handling of stale overrides. */}}
    json snapshot={{"properties",properties}};
    d["project_profiles"][item.path]=snapshot;return validate(d);
}
json projectProfile(const json& d,const std::string& source,const json& libraryProfiles){
    auto saved=d.value("project_profiles",json::object());
    return saved.contains(source)?saved.at(source):libraryProfiles.value(source,json::object());
}
