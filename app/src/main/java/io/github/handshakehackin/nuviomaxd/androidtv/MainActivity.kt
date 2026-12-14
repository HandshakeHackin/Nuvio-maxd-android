package io.github.handshakehackin.nuviomaxd.androidtv

import io.github.handshakehackin.nuviomaxd.androidtv.core.MenuText

import android.content.Intent
import io.github.handshakehackin.nuviomaxd.androidtv.core.CoreBridge
import org.json.JSONObject
import java.net.URI

class MainActivity : TvActivity() {
    private var checkedChangelog=false
    private var startPageOpened=false
    override fun onResume(){super.onResume();if(ready)render()}
    override fun render(){
        if(!startPageOpened){startPageOpened=true;when(CoreBridge.settings.optString("startPage","home")){
            "library"->go(BrowserActivity::class.java,JSONObject().put("screen","library"))
            "live"->go(LiveTvActivity::class.java)
            "sports"->go(FeaturesActivity::class.java,JSONObject().put("screen","sports"))
        }}
        screen(MenuText.get(this,"Nuvio Max'd · Android TV"),false)
        text("${BuildConfig.VERSION_NAME} · ${if(CoreBridge.context.optBoolean("pending"))"Account verification pending" else if(CoreBridge.signedIn)"Nuvio account" else "Guest profile"}")
        button(MenuText.get(this,"Browse catalogs")){go(BrowserActivity::class.java)}
        button(MenuText.get(this,"Search movies & series")){form("Search",listOf("Title" to false)){values->go(BrowserActivity::class.java,JSONObject().put("screen","search").put("query",values[0]))}}
        button(MenuText.get(this,"Library & Continue Watching")){go(BrowserActivity::class.java,JSONObject().put("screen","library"))}
        button(MenuText.get(this,"Addons & JavaScript providers")){go(AddonsActivity::class.java)}
        button(MenuText.get(this,"Sports Hub")){go(FeaturesActivity::class.java,JSONObject().put("screen","sports"))}
        button(MenuText.get(this,"Live TV")){go(LiveTvActivity::class.java)}
        button(MenuText.get(this,"IPTV movies & series")){go(LiveTvActivity::class.java,JSONObject().put("screen","iptv"))}
        button(MenuText.get(this,"Plex · Jellyfin · Emby")){go(MediaServersActivity::class.java)}
        if(CoreBridge.settings.optBoolean("torrents"))button(MenuText.get(this,"Torrents & Web Drop")){go(TorrentsActivity::class.java)}
        button(if(CoreBridge.signedIn)"Account & profiles" else "Sign in to Nuvio"){go(AccountsActivity::class.java)}
        button(MenuText.get(this,"Connected services & trackers")){go(AccountsActivity::class.java,JSONObject().put("screen","services"))}
        button(MenuText.get(this,"Play a link")){form("Play an HTTP(S) video link",listOf("Video URL" to false)){values->
            if(validStream(values[0]))play(JSONObject().put("url",values[0]).put("name","Direct video").put("type","direct"))else message("Enter a valid HTTP or HTTPS video link.")
        }}
        button(MenuText.get(this,"Settings")){go(SettingsActivity::class.java)}
        button(MenuText.get(this,"App updates")){startActivity(Intent(this,UpdateActivity::class.java))}
        button(MenuText.get(this,"About · What's new · Diagnostics")){go(SettingsActivity::class.java,JSONObject().put("screen","about"))}
        if(!checkedChangelog){
            checkedChangelog=true
            val seen=getSharedPreferences("app-news",MODE_PRIVATE)
            if(seen.getInt("version",0)!=BuildConfig.VERSION_CODE){
                seen.edit().putInt("version",BuildConfig.VERSION_CODE).apply()
                message(assets.open("release-notes.txt").bufferedReader().use{it.readText()})
            }
        }
    }
}

internal fun validStream(value: String): Boolean = try {
    val uri = URI(value)
    uri.scheme in listOf("https","http") && !uri.host.isNullOrBlank() && uri.rawUserInfo == null
} catch (_: Exception) { false }
