package io.github.ish4ra.qvanta.theme

import kotlinx.serialization.Serializable
import kotlinx.serialization.encodeToString
import kotlinx.serialization.json.Json

/**
 * Cross-device JSON Theme Profile compatible with qVanta Desktop
 * (`QVantaThemeEngine::exportThemeProfileJson`, formatVersion = 1).
 */
@Serializable
data class QVantaThemeProfileDto(
    val formatVersion: Int = 1,
    val mode: String = "auto",
    val fixedPresetId: String = "vanta-slate-dark",
    val autoDarkPresetId: String = "vanta-slate-dark",
    val autoLightPresetId: String = "vanta-slate-light",
    val progressBarStyle: String = "thin-line",
    val customAccentEnabled: Boolean = false,
    val customAccentColor: String? = null
)

data class QVantaThemeConfig(
    val mode: ThemeMode = ThemeMode.AUTO_SYSTEM,
    val fixedPresetId: String = "vanta-slate-dark",
    val autoDarkPresetId: String = "vanta-slate-dark",
    val autoLightPresetId: String = "vanta-slate-light",
    val progressBarStyle: ProgressBarStyle = ProgressBarStyle.THIN_LINE,
    val customAccentHex: String? = null
) {
    fun resolvePreset(systemIsDark: Boolean): QVantaThemePreset {
        val targetId = when (mode) {
            ThemeMode.FIXED_PRESET -> fixedPresetId
            ThemeMode.AUTO_SYSTEM -> if (systemIsDark) autoDarkPresetId else autoLightPresetId
        }
        return QVantaThemePresets.findById(targetId)
            ?: if (systemIsDark) QVantaThemePresets.defaultDark else QVantaThemePresets.defaultLight
    }
}

object QVantaThemeProfileJson {
    private val json = Json {
        prettyPrint = true
        ignoreUnknownKeys = true
        encodeDefaults = true
    }

    private val hexRegex = Regex("^#[0-9A-Fa-f]{6}$")

    fun export(config: QVantaThemeConfig): String {
        val dto = QVantaThemeProfileDto(
            formatVersion = 1,
            mode = config.mode.wireKey,
            fixedPresetId = config.fixedPresetId,
            autoDarkPresetId = config.autoDarkPresetId,
            autoLightPresetId = config.autoLightPresetId,
            progressBarStyle = config.progressBarStyle.wireKey,
            customAccentEnabled = !config.customAccentHex.isNullOrBlank(),
            customAccentColor = config.customAccentHex
        )
        return json.encodeToString(dto)
    }

    fun parse(rawJson: String): Result<QVantaThemeConfig> = runCatching {
        val dto = json.decodeFromString<QVantaThemeProfileDto>(rawJson)
        require(dto.formatVersion == 1) { "Unsupported qVanta theme profile version: ${dto.formatVersion}" }
        require(QVantaThemePresets.findById(dto.fixedPresetId) != null) {
            "Unknown preset id: ${dto.fixedPresetId}"
        }
        require(QVantaThemePresets.findById(dto.autoDarkPresetId) != null) {
            "Unknown dark preset id: ${dto.autoDarkPresetId}"
        }
        require(QVantaThemePresets.findById(dto.autoLightPresetId) != null) {
            "Unknown light preset id: ${dto.autoLightPresetId}"
        }
        val accentHex = if (dto.customAccentEnabled) {
            val candidate = dto.customAccentColor?.trim().orEmpty()
            require(hexRegex.matches(candidate)) { "Invalid hex custom accent color: $candidate" }
            candidate.uppercase()
        } else {
            null
        }
        QVantaThemeConfig(
            mode = ThemeMode.fromWireKey(dto.mode),
            fixedPresetId = dto.fixedPresetId,
            autoDarkPresetId = dto.autoDarkPresetId,
            autoLightPresetId = dto.autoLightPresetId,
            progressBarStyle = ProgressBarStyle.fromWireKey(dto.progressBarStyle),
            customAccentHex = accentHex
        )
    }

    fun parseHexColorLong(hex: String?): Long? {
        if (hex == null || !hexRegex.matches(hex.trim())) return null
        val rgb = hex.trim().substring(1).toLong(16)
        return 0xFF000000L or rgb
    }
}
