// Executed under requests; the profile context/path guard applies to every command.
if(command=="playback.active"){playing=jbool(args,"active");return {};}
if(command=="live.refresh"){
 if(backgrounded||playing){if(channel_refresh.due(now_seconds()))channel_refresh.finished(now_seconds(),sx::live_refresh::Outcome::deferred);return {{"deferred",true}};}
 if(channel_refresh.due(now_seconds())){std::vector<std::string> ids;for(const auto& [id,snapshot]:channel_cache)if(id!=unified_tv::source_id)ids.push_back(id);for(const auto& id:ids)try{channels(id,true);}catch(const Failure&){}channel_cache.erase(unified_tv::source_id);}return {};
}
if(command=="free.countries"){auto result=free_tv::countries(&cancelled);require(result.error.empty(),result.error);auto rows=json::array();for(const auto& c:result.rows)rows.push_back({{"code",c.code},{"name",c.name}});return rows;}
if(command=="live.preferences")return live_state();
if(command=="live.preferences.save"){
 auto local=state();auto live=live_state();const auto changes=jobj(args,"preferences");require(changes.is_object(),"Invalid live TV preferences.");
 for(auto key:{"free_tv_enabled","free_tv_countries","free_tv_disclaimer_version","free_tv_guide_offset_minutes","playlist_refresh_hours"})if(changes.contains(key))live[key]=changes[key];
 require(free_tv::valid_settings(live)&&sx::live_refresh::valid(live),"Invalid country, disclaimer or refresh choice.");local["live"]=live;persist(local);channel_cache.clear();channel_refresh.configure(sx::live_refresh::hours(live),now_seconds());return live;
}
if(command=="live.channel.edit"){
 auto local=state();auto live=live_state();std::string name=jstr(args,"name");bool hidden=jbool(args,"hidden");
 require(live_channel_prefs::set(live,jstr(args,"source"),jstr(args,"editKey"),args.contains("name")?&name:nullptr,args.contains("hidden")?&hidden:nullptr),"Invalid channel customization.");local["live"]=live;persist(local);return {};
}
if(command=="live.import"){
 const auto body=jstr(args,"playlist");require(body.size()<=16u<<20,"Playlists are limited to 16 MiB.");const auto parsed=live_tv::parse(body,"");require(parsed.error.empty()&&!parsed.channels.empty(),"Choose a valid M3U playlist with HTTP(S) channels.");
 auto local=state();require(local["liveSources"].size()<16,"Remove a source before importing another.");const auto id=identity(body);require(config_backup::save(profile_dir()+"/usb-playlist-"+id+".m3u",body),"Could not copy playlist into private storage.");json value{{"id",id},{"type","usb"},{"name",jstr(args,"name","Imported playlist")}};erase_rows(local["liveSources"],[&](const auto& row){return jstr(row,"id")==id;});local["liveSources"].push_back(value);persist(local);channel_cache.clear();return public_source(value);
}
if(command=="title.status"){
 auto status=nuvio_account_saved()?api(api_tracking(key,"status")):json::object();return {{"librarySource",jstr(status,"libraryPreferred","nuvio")},{"progressSource",jstr(status,"progressPreferred","nuvio")}};
}
if(command=="title.membership"){
 const auto item=jobj(args,"item");require(item.is_object()&&!jstr(item,"_id").empty(),"Missing title.");
 if(nuvio_account_saved()){
  auto result=api(api_library_membership_update(key,item,jbool(args,"add"),jstr(args,"source")));
  auto local=state();erase_rows(local["savedTitles"],[&](const auto& row){return jstr(row,"_id")==jstr(item,"_id");});persist(local);library(true);return result;
 }
 auto local=state();auto saved=item;saved.erase("state");saved["removed"]=!jbool(args,"add");saved["temp"]=false;erase_rows(local["savedTitles"],[&](const auto& row){return jstr(row,"_id")==jstr(item,"_id");});local["savedTitles"].push_back(saved);persist(local);return {{"synced",false},{"local",true}};
}
if(command=="title.batch.preview"||command=="title.batch.apply"){
 auto meta=parse_meta(jobj(args,"meta"));require(meta.type=="series"&&!meta.id.empty(),"Choose a series.");const bool mark=jbool(args,"watched",true);
 const auto history=nuvio_account_saved()?api(api_watched_get(key)):jobj(state(),"watched");std::set<std::string> watched;
 if(jobj(history,"entries").is_array())for(const auto& row:history["entries"])watched.insert(sx::title_actions::video_id(row));else if(history.is_object())for(auto it=history.begin();it!=history.end();++it)if(it.value()==true)watched.insert(it.key());
 auto entries=sx::title_actions::episodes(meta,meta.id,int(jnum(args,"season",-1)),mark,watched,now_epoch_ms());require(entries.is_array(),"The selected scope exceeds 5,000 episodes.");
 const auto digest=config_backup::hash(entries.dump());if(command=="title.batch.preview")return {{"count",entries.size()},{"digest",digest}};
 require(jstr(args,"digest")==digest&&size_t(jnum(args,"count"))==entries.size(),"Episode scope changed; review the count again.");
 if(nuvio_account_saved())return api(api_watched_batch(key,entries,mark,jstr(args,"source")));
 auto local=state();if(!jobj(local,"watched").is_object())local["watched"]=json::object();for(const auto& row:entries){local["watched"][sx::title_actions::video_id(row)]=mark;if(!jstr(row,"video_id").empty())local["watched"][jstr(row,"video_id")]=mark;}persist(local);return {{"local",true}};
}
if(command=="people.cast"){
 auto result=providers::title_people(parse_meta(jobj(args,"meta")),&cancelled,jstr(jobj(state(),"settings"),"menuLanguage","en"));require(result.error.empty(),result.error);
 auto rows=json::array();for(const auto& p:result.members)rows.push_back({{"id",p.id},{"name",p.name},{"role",p.role},{"character",p.character},{"photo",p.photo},{"crew",p.crew}});
 const auto label=age_ratings::badge(result.certifications,age_ratings::preference(jstr(jobj(state(),"settings"),"ageRatingCountry","US")));return {{"members",rows},{"certification",label}};
}
if(command=="people.person"){
 const auto p=jobj(args,"person");people::Member member{jstr(p,"id"),jstr(p,"name"),jstr(p,"role"),jstr(p,"photo"),jbool(p,"crew"),jstr(p,"character")};auto result=providers::person_details(member,&cancelled,jstr(jobj(state(),"settings"),"menuLanguage","en"));require(result.error.empty(),result.error);
 auto credits=json::array();for(const auto* list:{&result.movies,&result.series})for(const auto& c:*list)credits.push_back({{"id",c.id},{"type",c.type},{"name",c.name},{"poster",c.poster},{"overview",c.overview},{"year",c.year},{"role",c.role}});
 return {{"name",result.name},{"biography",result.biography},{"birthday",result.birthday},{"birthplace",result.birthplace},{"photo",result.photo},{"credits",credits}};
}
if(command=="people.resolve"){
 const auto c=jobj(args,"credit");auto result=providers::person_title({jstr(c,"id"),jstr(c,"type"),jstr(c,"name"),jstr(c,"poster"),jstr(c,"overview"),jstr(c,"year"),jstr(c,"role")},&cancelled);require(result.error.empty(),result.error);return {{"id",result.id},{"type",result.type}};
}
if(command=="tvdb.save"){auto prefs=iptv::load_private(profile_dir()+"/tvdb.json");prefs["api_key"]=jstr(args,"key");prefs["pin"]=jstr(args,"pin");require(config_backup::save(profile_dir()+"/tvdb.json",prefs.dump()),"Could not save TVDB credentials.");return {};}
if(command=="tvdb.test"){auto prefs=iptv::load_private(profile_dir()+"/tvdb.json");std::string error;require(tvdb::test({jstr(prefs,"api_key"),jstr(prefs,"pin")},error,&cancelled),error);return {};}
if(command=="tvdb.orders"||command=="tvdb.select"){
 auto prefs=iptv::load_private(profile_dir()+"/tvdb.json");auto meta=metadata("series",jstr(args,"id"));const auto order=jstr(args,"order");
 auto result=tvdb::load(meta,{jstr(prefs,"api_key"),jstr(prefs,"pin")},command=="tvdb.select"?order:"",&cancelled);require(result.error.empty(),result.error);
 if(command=="tvdb.select"){prefs["orders"][meta.id]=order;require(config_backup::save(profile_dir()+"/tvdb.json",prefs.dump()),"Could not save episode order.");return {};}
 auto rows=json::array({{{"id",""},{"name","Provider order"}}});for(const auto& o:result.orders)rows.push_back({{"id",o.id},{"name",o.name}});return rows;
}
if(command=="backup.export"){
 auto capture=capture_configuration();require(capture.error.empty(),capture.error);auto result=config_backup::encrypt(capture.snapshot,jstr(args,"passphrase"),&cancelled);require(result.error.empty(),result.error);return {{"data",b64(result.bytes)}};
}
if(command=="backup.import"){
 auto result=config_backup::decrypt(unb64(jstr(args,"data")),jstr(args,"passphrase"),backup_scope(),&cancelled);require(result.snapshot.contains("files")&&result.snapshot["files"].contains("android-configuration.json"),"Choose an Android TV configuration backup for this profile.");restore_configuration(result);return {{"restored",true}};
}
if(command=="drive.configure"){auto value=iptv::load_private(profile_dir()+"/android-drive.json");value["client_id"]=jstr(args,"clientId");value["client_secret"]=jstr(args,"clientSecret");value.erase("refresh_token");require(config_backup::save(profile_dir()+"/android-drive.json",value.dump()),"Could not save Drive registration.");return {};}
if(command=="drive.begin"){auto result=config_drive::begin(drive_application(),&cancelled);require(result.error.empty(),result.error);return {{"code",result.code},{"displayCode",result.user_code},{"url",result.url},{"interval",result.interval},{"expires",result.lifetime}};}
if(command=="drive.poll"){auto result=config_drive::poll(drive_application(),jstr(args,"code"),&cancelled);if(result.pending)return {{"pending",true},{"slow",result.slow}};require(result.error.empty(),result.error);auto value=iptv::load_private(profile_dir()+"/android-drive.json");value["refresh_token"]=result.refresh;require(config_backup::save(profile_dir()+"/android-drive.json",value.dump()),"Could not save Drive connection.");return {};}
if(command=="drive.disconnect"){auto value=iptv::load_private(profile_dir()+"/android-drive.json");value.erase("refresh_token");require(config_backup::save(profile_dir()+"/android-drive.json",value.dump()),"Could not disconnect Drive.");return {};}
if(command=="drive.review"||command=="drive.apply"){
 const auto pass=jstr(args,"passphrase");const auto token=drive_token();const auto scope=backup_scope();const auto drive_scope=config_backup::hash("android-tv:"+scope);auto remote=config_drive::download(token,drive_scope,&cancelled);require(remote.error.empty(),remote.error);
 auto local=capture_configuration();require(local.error.empty(),local.error);config_backup::Result decoded;if(!remote.missing){decoded=config_backup::decrypt(remote.bytes,pass,scope,&cancelled);require(decoded.error.empty(),decoded.error);require(jobj(decoded.snapshot,"files").contains("android-configuration.json"),"Choose an Android TV configuration backup.");}
 auto value=iptv::load_private(profile_dir()+"/android-drive.json");const auto remote_hash=remote.missing?"":config_backup::hash(decoded.snapshot.dump());const auto plan=config_drive::plan(jstr(value,"base"),local.hash,remote_hash,remote.missing);
 const auto ticket=config_backup::hash(local.hash+remote_hash+remote.etag);const auto label=plan==config_drive::Plan::equal?"equal":plan==config_drive::Plan::first_upload?"first_upload":plan==config_drive::Plan::upload?"upload":plan==config_drive::Plan::restore?"restore":"conflict";
 if(command=="drive.review")return {{"plan",label},{"ticket",ticket},{"remote",!remote.missing}};
 require(jstr(args,"ticket")==ticket,"Configuration changed; review Drive synchronization again.");const auto action=jstr(args,"action");require(action=="upload"||action=="restore","Choose a synchronization action.");
 if(action=="restore"){require(!remote.missing,"No Drive backup exists.");restore_configuration(decoded);value["base"]=remote_hash;}
 else{auto encrypted=config_backup::encrypt(local.snapshot,pass,&cancelled);require(encrypted.error.empty(),encrypted.error);auto uploaded=config_drive::upload(token,drive_scope,remote,encrypted.bytes,&cancelled);require(uploaded.error.empty(),uploaded.error);value["base"]=local.hash;}
 require(config_backup::save(profile_dir()+"/android-drive.json",value.dump()),"Could not save synchronization status.");return {};
}
if(command.starts_with("sports.")){
 using namespace sx::sports;auto local=state();auto prefs=load(local["settings"]);std::string catalogue_bytes;require(config_backup::read(assets_dir+"/sports-catalogue.json",catalogue_bytes,2u<<20),"Sports catalogue is missing.");auto cat=catalogue(catalogue_bytes);
 if(command=="sports.toggle"){auto name=jstr(args,"key");if(name=="enabled")prefs.enabled=!prefs.enabled;else if(name=="hide_scores")prefs.hide_scores=!prefs.hide_scores;else if(name=="only_channels")prefs.only_channels=!prefs.only_channels;else throw Failure("Invalid sports preference.");save(local["settings"],prefs);persist(local);return {};}
 if(command=="sports.region"){prefs.region=jstr(args,"region","ALL");prefs.utc_offset=std::clamp(int(jnum(args,"offset")),-720,840);save(local["settings"],prefs);persist(local);return {};}
 if(command=="sports.leagues"){auto rows=json::array();for(const auto& l:cat.leagues)rows.push_back({{"id",l.id},{"name",l.name}});return rows;}
 if(command=="sports.follow"){
  if(jobj(args,"team").is_object()){auto t=jobj(args,"team");Team team{jstr(t,"league"),jstr(t,"id"),jstr(t,"name"),jstr(t,"abbr")};require(safe_id(team.id)&&safe_id(team.league),"Invalid team.");auto found=std::find_if(prefs.teams.begin(),prefs.teams.end(),[&](const auto& p){return team_key(p)==team_key(team);});if(found!=prefs.teams.end())prefs.teams.erase(found);else{require(prefs.teams.size()<128,"Team limit reached.");prefs.teams.push_back(team);}}
  else {const auto id=jstr(args,"league");require(league(cat,id),"Unknown league.");auto& rows=jbool(args,"exclude")?prefs.excluded_leagues:prefs.followed_leagues;if(rows.count(id))rows.erase(id);else rows.insert(id);}save(local["settings"],prefs);persist(local);return {};
 }
 if(command=="sports.teams"){auto l=league(cat,jstr(args,"league"));require(l,"Unknown league.");json response;std::string error;require(fetch_json(espn_url(*l,true),response,error,20,&cancelled),error);auto rows=json::array();for(const auto& t:teams(response,*l))rows.push_back({{"league",t.league},{"id",t.id},{"name",t.name},{"abbr",t.abbr}});return rows;}
 if(command=="sports.events"){
  if(!prefs.enabled)return {{"enabled",false},{"events",json::array()}};
  feature_http::Query query;query.url=feed_url;query.limit=max_feed_bytes;auto response=feature_http::perform(query,&cancelled);require(response.ok(),"Sports feed is unavailable. Retry later.");auto snapshot=parse_feed(response.body,cat,now_epoch_ms()/1000);require(snapshot.error.empty(),snapshot.error);
  const auto view=jstr(args,"view");auto events=visible(snapshot,cat,prefs,view=="Following"?1:view=="Live"?2:0,now_epoch_ms()/1000);auto rows=json::array();
  std::vector<live_tv::Channel> available;if(prefs.only_channels&&!free_tv::sources(live_state()).empty())available=channels(unified_tv::source_id).channels;
  for(const auto& e:events){if(prefs.only_channels&&matches(e,available,{},prefs.region).empty())continue;if(rows.size()>=250)break;auto broadcasts=json::array();for(const auto& b:e.broadcasts)broadcasts.push_back(b);rows.push_back({{"id",e.id},{"league",e.league},{"title",e.title},{"time",event_time(e,prefs.utc_offset)},{"status",event_status(e,prefs.hide_scores,now_epoch_ms()/1000)},{"broadcasts",broadcasts}});}return {{"enabled",true},{"events",rows}};
 }
 if(command=="sports.channels"){
  const auto raw=jobj(args,"event");Event event;event.id=jstr(raw,"id");event.league=jstr(raw,"league");event.title=jstr(raw,"title");if(jobj(raw,"broadcasts").is_array())for(const auto& b:raw["broadcasts"])if(b.is_string())event.broadcasts.push_back(b.get<std::string>());
  auto& list=channels(unified_tv::source_id);auto rows=json::array();for(const auto& match:matches(event,list.channels,{},prefs.region)){const auto& c=list.channels[match.channel];rows.push_back({{"source",unified_tv::owner(c,unified_tv::source_id)},{"id",c.id},{"name",c.name},{"reason",match.reason}});}return rows;
 }
}
if(command=="search.suggestions"){
 ensure_addons();std::vector<std::vector<sx::search_keyboard::Suggestion>> batches;const auto query=jstr(args,"query");if(query.size()<2||query.size()>256)return json::array();size_t count=0;
 for(const auto& addon:addons)for(const auto& catalog:addon.catalogs)if(catalog.has_extra("search")&&!catalog.requires_other_than("search")&&count++<sx::search_suggestions::max_catalogs){auto result=sx::search_suggestions::fetch(addon.resource_url("catalog",catalog.type,catalog.id,"search="+url_encode(query)),&cancelled);batches.push_back(result.items);if(cancelled)throw Failure("Cancelled");}
 auto rows=json::array();for(const auto& row:sx::search_suggestions::merge(batches))rows.push_back({{"id",row.id},{"type",row.type},{"name",row.name},{"releaseInfo",row.year}});return rows;
}
if(command=="live.backups"){
 auto& list=channels(unified_tv::source_id);const auto origin=jstr(args,"source"),id=jstr(args,"id");size_t selected=list.channels.size();for(size_t i=0;i<list.channels.size();++i)if(unified_tv::owner(list.channels[i],unified_tv::source_id)==origin&&list.channels[i].id==id){selected=i;break;}
 auto rows=json::array();for(const auto index:live_channel_prefs::backups(list.channels,selected)){const auto& c=list.channels[index];rows.push_back({{"source",unified_tv::owner(c,unified_tv::source_id)},{"id",c.id},{"name",c.name}});}return rows;
}
if(command=="live.grid"){
 const auto view=jstr(args,"source",unified_tv::source_id);auto& list=channels(view);const auto offset=size_t(std::max(0.0,jnum(args,"offset")));auto rows=json::array();const auto end=std::min(list.channels.size(),offset+6);
 for(size_t i=offset;i<end;++i){const auto c=list.channels[i];const auto origin=unified_tv::owner(c,view);json programs=json::array();std::string notice;try{programs=dispatch("live.guide",{{"source",origin},{"id",c.id}});}catch(const Failure& error){notice=error.what();}rows.push_back({{"id",c.id},{"source",origin},{"name",live_channel_prefs::name(live_state(),view,c)},{"programs",programs},{"notice",notice}});if(cancelled)throw Failure("Cancelled");}
 return {{"channels",rows},{"total",list.channels.size()}};
}
if(command=="torrents.cache")return {{"bytes",bt::Engine::get().cache_storage_bytes()},{"notice",bt::Engine::get().cache_status()},{"removableAvailable",!removable_cache.empty()}};
if(command=="torrents.cache.clear"){std::string error;require(bt::Engine::get().clear_cache(&error),error);return {};}
