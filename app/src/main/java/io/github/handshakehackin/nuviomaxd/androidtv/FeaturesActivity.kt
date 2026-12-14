package io.github.handshakehackin.nuviomaxd.androidtv

import android.content.Intent
import android.util.Base64
import io.github.handshakehackin.nuviomaxd.androidtv.core.*
import org.json.JSONObject
import java.io.ByteArrayOutputStream

/** Profile-scoped adapters for the new portable Max'd services. */
class FeaturesActivity:TvActivity(){
    private var passphrase=""
    private var fileContext=""
    override fun render(){when(payload.optString("screen")){"guide"->guide();"person"->person();"sports"->sports();"playlist"->playlist();else->backup()}}
    private fun playlist(){
        screen(MenuText.get(this,"Import M3U playlist"))
        text("Choose a playlist from USB or Android storage. Max'd keeps a private copy, up to 16 MiB.")
        button(MenuText.get(this,"Choose M3U file")){pick(73,false)}
    }
    private fun backup(){
        screen(MenuText.get(this,"Configuration backup & Google Drive"))
        text("Encrypted backups contain this profile's app, addon, provider, channel and TVDB settings. Account sessions, connected-service tokens and watch history are excluded. Keep the passphrase safe; it cannot be recovered.")
        button(MenuText.get(this,"Export encrypted backup")){form("Backup passphrase (at least 12 characters)",listOf("Passphrase" to true)){v->passphrase=v[0];pick(71,true)}}
        button(MenuText.get(this,"Restore encrypted backup")){form("Restore configuration",listOf("Passphrase" to true)){v->passphrase=v[0];pick(72,false)}}
        text("Drive is optional and manual. Register your own Google TV / limited-input-device OAuth application with drive.file access.")
        button(MenuText.get(this,"Configure Google OAuth registration")){form("Google TV OAuth registration",listOf("Client ID" to false,"Client secret" to true)){v->work("drive.configure",JSONObject().put("clientId",v[0]).put("clientSecret",v[1])){message("Registration saved. Connect Drive next.")}}}
        button(MenuText.get(this,"Connect Google Drive")){work("drive.begin"){value->val result=obj(value)
            pair(result.optString("displayCode"),result.optString("url"),"Authorize the displayed Google application.",result.optInt("interval",5),result.optInt("expires",600),"drive.poll",JSONObject().put("code",result.optString("code"))){message("Google Drive connected.")}
        }}
        button(MenuText.get(this,"Review Drive synchronization")){form("Encrypted Drive backup",listOf("Backup passphrase" to true)){v->val args=JSONObject().put("passphrase",v[0]);work("drive.review",args){value->val result=obj(value)
            if(result.optString("plan")=="equal"){message("Local and Drive configuration match.");return@work}
            val options=mutableListOf("Upload this TV's configuration");if(result.optBoolean("remote"))options.add("Restore Drive configuration on this TV")
            choose("Drive: ${result.optString("plan")} · review both versions",options){choice->confirm(if(choice==0)"Replace the encrypted Drive configuration with this TV's configuration?" else "Replace this profile's configuration with the encrypted Drive backup?"){
                work("drive.apply",JSONObject(args.toString()).put("ticket",result.optString("ticket")).put("action",if(choice==0)"upload" else "restore")){CoreBridge.refreshSettings();message("Configuration synchronized.")}
            }}
        }}}
        button(MenuText.get(this,"Disconnect Google Drive")){work("drive.disconnect"){message("Drive disconnected on this TV.")}}
    }
    private fun pick(request:Int,create:Boolean){
        fileContext=CoreBridge.context.toString()
        startActivityForResult(Intent(if(create)Intent.ACTION_CREATE_DOCUMENT else Intent.ACTION_OPEN_DOCUMENT).apply{type=if(request==73)"*/*" else "application/octet-stream";addCategory(Intent.CATEGORY_OPENABLE);if(create)putExtra(Intent.EXTRA_TITLE,"NuvioMaxd-AndroidTV-configuration.nmb")},request)
    }
    @Deprecated("Android document result callback")
    override fun onActivityResult(requestCode:Int,resultCode:Int,data:Intent?){
        super.onActivityResult(requestCode,resultCode,data)
        if(resultCode!=RESULT_OK){passphrase="";return}
        val uri=data?.data?:return;val expected=fileContext;val secret=passphrase;passphrase=""
        val scope=CoreBridge.profileKey
        CoreBridge.workers.submit{
            try{
                check(expected==CoreBridge.context.toString()){ "The active profile changed. Choose the file again." }
                if(requestCode==71){
                    val result=CoreBridge.objectResult("backup.export",JSONObject().put("passphrase",secret).put("profileKey",scope));check(expected==CoreBridge.context.toString())
                    contentResolver.openOutputStream(uri,"wt")!!.use{it.write(Base64.decode(result.getString("data"),Base64.NO_WRAP))}
                }else{
                    val bytes=contentResolver.openInputStream(uri)!!.use{input->val out=ByteArrayOutputStream();val buffer=ByteArray(32768);var n=input.read(buffer);while(n>=0){check(out.size()+n<=16*1024*1024+52){"Files are limited to 16 MiB."};out.write(buffer,0,n);n=input.read(buffer)};out.toByteArray()}
                    check(expected==CoreBridge.context.toString())
                    if(requestCode==73)CoreBridge.request("live.import",JSONObject().put("playlist",bytes.toString(Charsets.UTF_8)).put("profileKey",scope))
                    else CoreBridge.request("backup.import",JSONObject().put("data",Base64.encodeToString(bytes,Base64.NO_WRAP)).put("passphrase",secret).put("profileKey",scope))
                }
                CoreBridge.refreshSettings();main.post{if(!isDestroyed){message(if(requestCode==73)"Playlist copied into this profile." else "Configuration file completed.");render()}}
            }catch(e:Exception){main.post{if(!isDestroyed)message(e.message?:"Could not process this file.")}}
        }
    }
    private fun person(){
        screen(payload.optJSONObject("person")?.optString("name")?:"Person")
        work("people.person",payload){value->val p=obj(value);text(p.optString("biography"));text(listOf(p.optString("birthday"),p.optString("birthplace")).filter{it.isNotBlank()}.joinToString(" · "))
            p.optJSONArray("credits")?.objects()?.forEach{credit->posterRow(body,credit.optString("name"),credit.optString("year")+" · "+credit.optString("role"),credit.optString("poster")){
                work("people.resolve",JSONObject().put("credit",credit)){resolved->go(BrowserActivity::class.java,obj(resolved).put("screen","detail"))}
            }}
        }
    }
    private fun guide(){
        screen("TV guide")
        text("Select a channel to watch. Move across programme cells for details.")
        work("live.grid",payload){value->val result=obj(value)
            val scroll=android.widget.HorizontalScrollView(this);val table=android.widget.LinearLayout(this).apply{orientation=android.widget.LinearLayout.VERTICAL};scroll.addView(table);body.addView(scroll)
            result.optJSONArray("channels")?.objects()?.forEach{channel->
                val row=android.widget.LinearLayout(this).apply{orientation=android.widget.LinearLayout.HORIZONTAL};table.addView(row)
                fun cell(label:String,action:()->Unit){val button=android.widget.Button(this).apply{text=label;isFocusable=true;minHeight=dp(80);setOnClickListener{action()}};row.addView(button,android.widget.LinearLayout.LayoutParams(dp(240),-2))}
                cell(channel.optString("name")){work("live.play",JSONObject().put("source",channel.optString("source")).put("id",channel.optString("id"))){play(obj(it))}}
                val programs=channel.optJSONArray("programs")?.objects().orEmpty()
                if(programs.isEmpty())cell("No guide information"){message(channel.optString("notice"))}
                programs.take(24).forEach{program->val time=java.text.SimpleDateFormat("HH:mm",java.util.Locale.getDefault()).format(java.util.Date(program.optLong("start")*1000));cell(time+" · "+program.optString("title")){message(time+" · "+program.optString("title"))}}
            }
            val offset=payload.optInt("offset");if(offset+6<result.optInt("total"))button("More channels ›"){payload.put("offset",offset+6);render()}
            if(offset>0)button("Previous channels"){payload.put("offset",(offset-6).coerceAtLeast(0));render()}
        }
    }
    private fun sports(){
        screen(MenuText.get(this,"Sports Hub"))
        button(MenuText.get(this,"Sports preferences")){choose("Sports Hub",listOf("Enable / disable","Hide / show scores","Only events with matching channels","Follow a league","Follow a team","Exclude a league","Region / UTC offset")){choice->
            if(choice<3)work("sports.toggle",JSONObject().put("key",listOf("enabled","hide_scores","only_channels")[choice])){render()}
            else if(choice==6)form("Sports region",listOf("Region (ALL, US, GB…)" to false,"UTC offset minutes" to false)){v->work("sports.region",JSONObject().put("region",v[0]).put("offset",v[1].toIntOrNull()?:0)){render()}}
            else work("sports.leagues"){value->val rows=arr(value).objects();choose("Choose league",rows.map{it.optString("name")}){index->val league=rows[index].optString("id")
                if(choice==4)work("sports.teams",JSONObject().put("league",league)){teamsValue->val teams=arr(teamsValue).objects();choose("Follow / unfollow team",teams.map{it.optString("name")}){t->work("sports.follow",JSONObject().put("team",teams[t])){render()}}}
                else work("sports.follow",JSONObject().put("league",league).put("exclude",choice==5)){render()}
            }}
        }}
        work("sports.events",payload){value->val result=obj(value);if(!result.optBoolean("enabled")){text("Sports Hub is optional. Enable it in Sports preferences.");return@work}
            button("View: ${payload.optString("view","All")}"){choose("Sports view",listOf("All","Following","Live")){payload.put("view",listOf("All","Following","Live")[it]);render()}}
            result.optJSONArray("events")?.objects()?.forEach{event->button(event.optString("title")+"\n"+event.optString("time")+" · "+event.optString("status")){
                work("sports.channels",JSONObject().put("event",event)){channelsValue->val rows=arr(channelsValue).objects();choose("Possible channels · verify the programme",rows.map{it.optString("name")+" · "+it.optString("reason")}){index->work("live.play",rows[index]){play(obj(it))}}}
            }}
        }
    }
}
