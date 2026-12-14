package io.github.handshakehackin.nuviomaxd.androidtv.player
import org.junit.Assert.*
import org.junit.Test
class SubtitleTextTest {
    @Test fun thaiLegacy(){val text="สวัสดีครับ";assertEquals(text,SubtitleText.decode(text.toByteArray(charset("windows-874")),"tha"))}
    @Test fun utf8TakesPriority(){val text="ภาษาไทย 日本語";assertEquals(text,SubtitleText.decode(text.toByteArray(Charsets.UTF_8),"tha"))}
    @Test fun utf16Bom(){assertEquals("Hello",SubtitleText.decode(byteArrayOf(0xff.toByte(),0xfe.toByte())+"Hello".toByteArray(Charsets.UTF_16LE),"eng"))}
    @Test(expected=IllegalStateException::class) fun rejectUnknownLegacy(){SubtitleText.decode(byteArrayOf(0xff.toByte()),"eng")}
}
