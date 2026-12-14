json dispatch(const std::string&,const json&);
// Android adapters for upstream 1.0.1.4 features. Included inside the serialized dispatcher namespace.
std::string b64(const std::string& bytes){std::string out(4*((bytes.size()+2)/3),'\0');EVP_EncodeBlock(reinterpret_cast<unsigned char*>(out.data()),reinterpret_cast<const unsigned char*>(bytes.data()),int(bytes.size()));return out;}
std::string unb64(const std::string& value){require(!value.empty()&&value.size()<=24u<<20&&value.size()%4==0,"Invalid backup file.");std::string out(value.size()/4*3,'\0');int n=EVP_DecodeBlock(reinterpret_cast<unsigned char*>(out.data()),reinterpret_cast<const unsigned char*>(value.data()),int(value.size()));require(n>=0,"Invalid backup file.");if(value.ends_with("="))--n;if(value.ends_with("=="))--n;out.resize(n);return out;}
void apply_tvdb(Meta& meta,json& raw,const std::string* selected=nullptr){
 if(meta.type!="series")return;
 auto prefs=iptv::load_private(profile_dir()+"/tvdb.json");const auto order=selected?*selected:jstr(jobj(prefs,"orders"),meta.id.c_str());
 if(order.empty())return;
 auto result=tvdb::load(meta,{jstr(prefs,"api_key"),jstr(prefs,"pin")},order,&cancelled);
 if(!result.error.empty()){raw["orderNotice"]=result.error;return;}
 meta=result.meta;auto videos=json::array();
 for(const auto& video:meta.videos){json row;for(const auto& old:jobj(raw,"videos"))if(jstr(old,"id")==video.id){row=old;break;}if(!row.is_object())row=json::object();row["id"]=video.id;row["season"]=video.season;row["episode"]=video.episode;row["title"]=video.title;row["released"]=video.released;row["order_season"]=video.order_season;row["order_episode"]=video.order_episode;row["order_id"]=video.order_id;videos.push_back(row);}
 raw["videos"]=videos;raw["episodeOrder"]=order;
}
std::string backup_scope(){auto result=api(api_configuration_capture(nuvio_profile_key(),profile_dir(),&cancelled));return jstr(jobj(result,"snapshot"),"scope");}
json backup_configuration(){auto local=state();json out=json::object();for(auto k:{"settings","addons","providerPreferences","liveSources","live","favoriteChannels"})if(local.contains(k))out[k]=local[k];return out;}
config_backup::Result capture_configuration(){
 require(config_backup::save(profile_dir()+"/live-tv.json",live_state().dump()),"Could not prepare channel backup.");
 require(config_backup::save(profile_dir()+"/android-configuration.json",backup_configuration().dump()),"Could not prepare configuration backup.");
 auto value=api(api_configuration_capture(nuvio_profile_key(),profile_dir(),&cancelled));config_backup::Result result;result.snapshot=jobj(value,"snapshot");result.hash=jstr(value,"hash");return result;
}
void restore_configuration(const config_backup::Result& result){
 require(result.error.empty(),result.error);auto current=api(api_configuration_capture(nuvio_profile_key(),profile_dir(),&cancelled));
 api(api_configuration_restore(nuvio_profile_key(),profile_dir(),result.snapshot,jstr(current,"hash")));
 operation_context=nuvio_profile_key();operation_path=profile_storage();
 auto restored=iptv::load_private(profile_dir()+"/android-configuration.json");auto local=state();for(auto k:{"settings","addons","providerPreferences","liveSources","live","favoriteChannels"})if(restored.contains(k))local[k]=restored[k];persist(local);changed_profile();
}
config_drive::Application drive_application(){auto value=iptv::load_private(profile_dir()+"/android-drive.json");return {jstr(value,"client_id"),jstr(value,"client_secret"),jstr(value,"refresh_token")};}
std::string drive_token(){auto result=config_drive::refresh(drive_application(),&cancelled);require(result.error.empty(),result.error);return result.access;}
