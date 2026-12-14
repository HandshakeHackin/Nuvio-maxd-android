package io.github.handshakehackin.nuviomaxd.androidtv.core

import android.content.Context
import org.json.JSONObject

/** Only explicitly marked application strings enter this translator. */
object MenuText {
    private var language=""
    private var strings=JSONObject()
    @Synchronized fun get(context:Context,text:String):String{
        val selected=CoreBridge.settings.optString("menuLanguage","en")
        if(selected!=language){language=selected;strings=runCatching{JSONObject(context.assets.open("locales/$selected.json").bufferedReader().use{it.readText()}).getJSONObject("strings")}.getOrDefault(JSONObject())}
        return strings.optString(text,text)
    }
}
