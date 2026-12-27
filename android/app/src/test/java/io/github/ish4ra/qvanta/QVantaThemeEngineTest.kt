package io.github.ish4ra.qvanta

import io.github.ish4ra.qvanta.theme.ProgressBarStyle
import io.github.ish4ra.qvanta.theme.QVantaThemeConfig
import io.github.ish4ra.qvanta.theme.QVantaThemePresets
import io.github.ish4ra.qvanta.theme.QVantaThemeProfileJson
import io.github.ish4ra.qvanta.theme.ThemeMode
import io.github.ish4ra.qvanta.ui.components.QVantaSupportChannels
import org.junit.Assert.assertEquals
import org.junit.Assert.assertNotNull
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Test

class QVantaThemeEngineTest {

    @Test
    fun allFifteenDesktopParityPresetsExistWithUniqueIds() {
        assertEquals(15, QVantaThemePresets.all.size)
        val ids = QVantaThemePresets.all.map { it.id }.toSet()
        assertEquals(15, ids.size)
        assertTrue(ids.contains("vanta-slate-dark"))
        assertTrue(ids.contains("vanta-slate-light"))
        assertTrue(ids.contains("obsidian-pine-dark"))
        assertTrue(ids.contains("warm-parchment-light"))
        assertTrue(ids.contains("vanta-oled"))
        assertTrue(ids.contains("catppuccin-mocha"))
        assertTrue(ids.contains("gruvbox-light"))

        val oled = QVantaThemePresets.findById("vanta-oled")
        assertNotNull(oled)
        assertEquals(0xFF000000L, oled!!.canvas)
    }

    @Test
    fun desktopCompatibleJsonProfileRoundTripsAndValidates() {
        val original = QVantaThemeConfig(
            mode = ThemeMode.FIXED_PRESET,
            fixedPresetId = "tokyo-night",
            autoDarkPresetId = "obsidian-pine-dark",
            autoLightPresetId = "warm-parchment-light",
            progressBarStyle = ProgressBarStyle.FILLED_PILL,
            customAccentHex = "#8B5CF6"
        )
        val json = QVantaThemeProfileJson.export(original)
        val parsed = QVantaThemeProfileJson.parse(json).getOrThrow()

        assertEquals(original, parsed)

        // Import payload exported directly from qVanta Desktop (with extra Desktop-only fields)
        val desktopPayload = """
            {
              "formatVersion": 1,
              "mode": "auto",
              "fixedPresetId": "dracula",
              "autoDarkPresetId": "vanta-slate-dark",
              "autoLightPresetId": "vanta-slate-light",
              "progressBarStyle": "thin-line",
              "layoutDensity": "compact",
              "windowsBackdrop": "mica",
              "customAccentEnabled": false,
              "macSidebarVibrancy": true
            }
        """.trimIndent()
        val fromDesktop = QVantaThemeProfileJson.parse(desktopPayload).getOrThrow()
        assertEquals(ThemeMode.AUTO_SYSTEM, fromDesktop.mode)
        assertEquals("dracula", fromDesktop.fixedPresetId)
        assertNull(fromDesktop.customAccentHex)

        // Reject unsupported version and unknown preset
        assertTrue(QVantaThemeProfileJson.parse("""{"formatVersion":99,"fixedPresetId":"dracula"}""").isFailure)
        assertTrue(QVantaThemeProfileJson.parse("""{"formatVersion":1,"fixedPresetId":"no-such-theme"}""").isFailure)
    }

    @Test
    fun supportChannelsContainExactOfficialUrls() {
        val urls = QVantaSupportChannels.all.map { it.url }
        assertEquals(
            listOf(
                "https://github.com/sponsors/ish4ra",
                "https://ko-fi.com/ish4ra",
                "https://www.patreon.com/c/ish4ra"
            ),
            urls
        )
    }
}
