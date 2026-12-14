package io.github.handshakehackin.nuviomaxd.androidtv.player

import android.content.Context
import android.net.Uri
import okhttp3.OkHttpClient
import okhttp3.Request
import org.json.JSONObject
import java.io.ByteArrayOutputStream
import java.io.File
import java.nio.ByteBuffer
import java.nio.charset.CodingErrorAction
import java.nio.charset.StandardCharsets
import java.util.UUID
import java.util.concurrent.TimeUnit
import java.util.zip.GZIPInputStream

object SubtitleText {
    fun decode(bytes:ByteArray,language:String):String{
        if(bytes.size>=2&&bytes[0]==0xff.toByte()&&bytes[1]==0xfe.toByte())return String(bytes,2,bytes.size-2,Charsets.UTF_16LE)
        if(bytes.size>=2&&bytes[0]==0xfe.toByte()&&bytes[1]==0xff.toByte())return String(bytes,2,bytes.size-2,Charsets.UTF_16BE)
        val utf8=runCatching{StandardCharsets.UTF_8.newDecoder().onMalformedInput(CodingErrorAction.REPORT).onUnmappableCharacter(CodingErrorAction.REPORT).decode(ByteBuffer.wrap(bytes)).toString()}.getOrNull()
        if(utf8!=null)return utf8.removePrefix("\uFEFF")
        check(language.lowercase().substringBefore('-') in listOf("th","tha")){"Subtitle text uses an unsupported encoding."}
        return String(bytes,charset("windows-874"))
    }
}

/** Download addon text without carrying any playback or account headers. */
object SubtitleFiles {
    private const val limit=8*1024*1024
    private val client=OkHttpClient.Builder().connectTimeout(15,TimeUnit.SECONDS).readTimeout(20,TimeUnit.SECONDS).callTimeout(45,TimeUnit.SECONDS).build()
    fun prepare(context:Context,track:JSONObject):JSONObject{
        val url=track.optString("url");check(HeaderScope.origin(url)!=null){"Invalid subtitle URL."}
        client.newCall(Request.Builder().url(url).build()).execute().use{response->
            check(response.isSuccessful){"Subtitle download failed."}
            val body=response.body?:error("Empty subtitle file.");check(body.contentLength()<=limit){"Subtitle file exceeds 8 MiB."}
            val input=body.byteStream().buffered();input.mark(2);val first=input.read();val second=input.read();input.reset()
            val source=if(first==0x1f&&second==0x8b)GZIPInputStream(input)else input
            val output=ByteArrayOutputStream();source.use{stream->val buffer=ByteArray(16384);var n=stream.read(buffer);while(n>=0){check(output.size()+n<=limit){"Subtitle file exceeds 8 MiB."};output.write(buffer,0,n);n=stream.read(buffer)}}
            val text=SubtitleText.decode(output.toByteArray(),track.optString("lang"));check(text.contains("-->")||text.contains("[Script Info]")||text.contains("[V4+ Styles]")){"This is not a supported text subtitle file."}
            val extension=if(text.contains("[Script Info]"))"ass" else if(text.trimStart().startsWith("WEBVTT"))"vtt" else "srt"
            val directory=File(context.cacheDir,"subtitles").apply{mkdirs()};directory.listFiles().orEmpty().filter{it.lastModified()<System.currentTimeMillis()-24*60*60*1000}.forEach{it.delete()}
            val file=File(directory,"${UUID.randomUUID()}.$extension");file.writeText(text,Charsets.UTF_8)
            return JSONObject(track.toString()).put("url",Uri.fromFile(file).toString())
        }
    }
}
