package io.github.ish4ra.qvanta.theme

import androidx.compose.ui.graphics.Color

enum class ProgressBarStyle(val wireKey: String, val label: String) {
    THIN_LINE("thin-line", "Thin-Line"),
    FILLED_PILL("filled-pill", "Filled-Pill"),
    CLASSIC("classic", "Classic");

    companion object {
        fun fromWireKey(raw: String?): ProgressBarStyle =
            entries.firstOrNull { it.wireKey.equals(raw, ignoreCase = true) } ?: THIN_LINE
    }
}

enum class ThemeMode(val wireKey: String, val label: String) {
    AUTO_SYSTEM("auto", "Auto System"),
    FIXED_PRESET("preset", "Fixed Theme");

    companion object {
        fun fromWireKey(raw: String?): ThemeMode = when (raw?.lowercase()) {
            "preset" -> FIXED_PRESET
            else -> AUTO_SYSTEM
        }
    }
}

data class QVantaThemePreset(
    val id: String,
    val name: String,
    val description: String,
    val isDark: Boolean,
    val canvas: Long,
    val surface: Long,
    val card: Long,
    val border: Long,
    val textPrimary: Long,
    val textSecondary: Long,
    val textMuted: Long,
    val accent: Long,
    val accentMuted: Long,
    val downloadColor: Long,
    val uploadColor: Long,
    val successColor: Long,
    val warningColor: Long,
    val dangerColor: Long,
    val defaultProgressBarStyle: ProgressBarStyle = ProgressBarStyle.THIN_LINE
) {
    fun canvasColor() = Color(canvas)
    fun surfaceColor() = Color(surface)
    fun cardColor() = Color(card)
    fun borderColor() = Color(border)
    fun textPrimaryColor() = Color(textPrimary)
    fun textSecondaryColor() = Color(textSecondary)
    fun textMutedColor() = Color(textMuted)
    fun accentColor() = Color(accent)
    fun accentMutedColor() = Color(accentMuted)
    fun downloadTint() = Color(downloadColor)
    fun uploadTint() = Color(uploadColor)
    fun successTint() = Color(successColor)
    fun warningTint() = Color(warningColor)
    fun dangerTint() = Color(dangerColor)
}

object QVantaThemePresets {
    val all: List<QVantaThemePreset> = listOf(
        QVantaThemePreset(
            id = "vanta-slate-dark",
            name = "Vanta Slate Dark",
            description = "Neutral charcoal floating cards with Horizon teal accents",
            isDark = true,
            canvas = 0xFF121212,
            surface = 0xFF191919,
            card = 0xFF1E1F22,
            border = 0xFF2E3136,
            textPrimary = 0xFFEDEDED,
            textSecondary = 0xFFA1A1AA,
            textMuted = 0xFF71717A,
            accent = 0xFF52C3AF,
            accentMuted = 0xFF1F766D,
            downloadColor = 0xFF52C3AF,
            uploadColor = 0xFF60A5FA,
            successColor = 0xFF4ADE80,
            warningColor = 0xFFFBBF24,
            dangerColor = 0xFFF87171,
            defaultProgressBarStyle = ProgressBarStyle.THIN_LINE
        ),
        QVantaThemePreset(
            id = "vanta-slate-light",
            name = "Vanta Slate Light",
            description = "Warm alabaster surfaces with deep Horizon teal",
            isDark = false,
            canvas = 0xFFEBEAE6,
            surface = 0xFFF4F3EF,
            card = 0xFFFBFAF8,
            border = 0xFFD9D6CE,
            textPrimary = 0xFF1E1F22,
            textSecondary = 0xFF5A5E66,
            textMuted = 0xFF7D828C,
            accent = 0xFF1F766D,
            accentMuted = 0xFF2FA396,
            downloadColor = 0xFF1F766D,
            uploadColor = 0xFF2563EB,
            successColor = 0xFF16A34A,
            warningColor = 0xFFD97706,
            dangerColor = 0xFFDC2626,
            defaultProgressBarStyle = ProgressBarStyle.THIN_LINE
        ),
        QVantaThemePreset(
            id = "obsidian-pine-dark",
            name = "Obsidian Pine Dark",
            description = "Deep pine charcoal surfaces with sky blue Filled-Pill bars",
            isDark = true,
            canvas = 0xFF101715,
            surface = 0xFF151F1C,
            card = 0xFF1B2724,
            border = 0xFF2A3B36,
            textPrimary = 0xFFE7EFEA,
            textSecondary = 0xFF97ADA4,
            textMuted = 0xFF697E76,
            accent = 0xFF4D92CD,
            accentMuted = 0xFF2E6B9E,
            downloadColor = 0xFF4D92CD,
            uploadColor = 0xFF52C3AF,
            successColor = 0xFF4ADE80,
            warningColor = 0xFFFBBF24,
            dangerColor = 0xFFF87171,
            defaultProgressBarStyle = ProgressBarStyle.FILLED_PILL
        ),
        QVantaThemePreset(
            id = "warm-parchment-light",
            name = "Warm Parchment Light",
            description = "Warm paper parchment cards with slate blue accents",
            isDark = false,
            canvas = 0xFFEAE3D5,
            surface = 0xFFF0EAE0,
            card = 0xFFF8F5EE,
            border = 0xFFD8CEBC,
            textPrimary = 0xFF2D2926,
            textSecondary = 0xFF6E655D,
            textMuted = 0xFF8C8279,
            accent = 0xFF2B6EA9,
            accentMuted = 0xFF3E84C2,
            downloadColor = 0xFF2B6EA9,
            uploadColor = 0xFF1F766D,
            successColor = 0xFF15803D,
            warningColor = 0xFFB45309,
            dangerColor = 0xFFB91C1C,
            defaultProgressBarStyle = ProgressBarStyle.FILLED_PILL
        ),
        QVantaThemePreset(
            id = "vanta-oled",
            name = "Vanta OLED",
            description = "True #000000 OLED canvas with emerald glow",
            isDark = true,
            canvas = 0xFF000000,
            surface = 0xFF090A0B,
            card = 0xFF101214,
            border = 0xFF22262B,
            textPrimary = 0xFFF5F5F5,
            textSecondary = 0xFF9A9FA6,
            textMuted = 0xFF666C73,
            accent = 0xFF22D399,
            accentMuted = 0xFF17926A,
            downloadColor = 0xFF22D399,
            uploadColor = 0xFF38BDF8,
            successColor = 0xFF34D399,
            warningColor = 0xFFFBBF24,
            dangerColor = 0xFFF87171
        ),
        QVantaThemePreset(
            id = "vanta-noir",
            name = "Vanta Noir",
            description = "Stealth monochrome obsidian surfaces",
            isDark = true,
            canvas = 0xFF0C0D10,
            surface = 0xFF13151A,
            card = 0xFF191C23,
            border = 0xFF2A2F3A,
            textPrimary = 0xFFE5E7EB,
            textSecondary = 0xFF9CA3AF,
            textMuted = 0xFF6B7280,
            accent = 0xFFAEB7C4,
            accentMuted = 0xFF4B5563,
            downloadColor = 0xFFCBD5E1,
            uploadColor = 0xFF94A3B8,
            successColor = 0xFF4ADE80,
            warningColor = 0xFFFBBF24,
            dangerColor = 0xFFF87171
        ),
        QVantaThemePreset(
            id = "macos-tahoe-dark",
            name = "macOS Tahoe Dark",
            description = "Native dark slate surfaces with Tahoe blue",
            isDark = true,
            canvas = 0xFF1C1C1E,
            surface = 0xFF242426,
            card = 0xFF2C2C2E,
            border = 0xFF3A3A3C,
            textPrimary = 0xFFF2F2F7,
            textSecondary = 0xFFAEAEB2,
            textMuted = 0xFF7C7C80,
            accent = 0xFF1F8BFF,
            accentMuted = 0xFF0A66D6,
            downloadColor = 0xFF1F8BFF,
            uploadColor = 0xFF30D158,
            successColor = 0xFF30D158,
            warningColor = 0xFFFFD60A,
            dangerColor = 0xFFFF453A
        ),
        QVantaThemePreset(
            id = "macos-tahoe-light",
            name = "macOS Tahoe Light",
            description = "Clean crisp light surfaces with Tahoe blue",
            isDark = false,
            canvas = 0xFFF2F2F7,
            surface = 0xFFF7F7FA,
            card = 0xFFFFFFFF,
            border = 0xFFD8D8DF,
            textPrimary = 0xFF1C1C1E,
            textSecondary = 0xFF636366,
            textMuted = 0xFF8E8E93,
            accent = 0xFF007AFF,
            accentMuted = 0xFF005EC4,
            downloadColor = 0xFF007AFF,
            uploadColor = 0xFF34C759,
            successColor = 0xFF248A3D,
            warningColor = 0xFFB25000,
            dangerColor = 0xFFD70015
        ),
        QVantaThemePreset(
            id = "catppuccin-mocha",
            name = "Catppuccin Mocha",
            description = "Soothing pastel mocha dark palette",
            isDark = true,
            canvas = 0xFF1E1E2E,
            surface = 0xFF181825,
            card = 0xFF2A2B3D,
            border = 0xFF3E4059,
            textPrimary = 0xFFCDD6F4,
            textSecondary = 0xFFA6ADC8,
            textMuted = 0xFF7F849C,
            accent = 0xFFCBA6F7,
            accentMuted = 0xFF8839EF,
            downloadColor = 0xFF89B4FA,
            uploadColor = 0xFFA6E3A1,
            successColor = 0xFFA6E3A1,
            warningColor = 0xFFF9E2AF,
            dangerColor = 0xFFF38BA8
        ),
        QVantaThemePreset(
            id = "catppuccin-latte",
            name = "Catppuccin Latte",
            description = "Crisp pastel latte light palette",
            isDark = false,
            canvas = 0xFFE6E9EF,
            surface = 0xFFEFF1F5,
            card = 0xFFF7F8FA,
            border = 0xFFCCD0DA,
            textPrimary = 0xFF4C4F69,
            textSecondary = 0xFF6C6F85,
            textMuted = 0xFF8C8FA1,
            accent = 0xFF8839EF,
            accentMuted = 0xFF7287FD,
            downloadColor = 0xFF1E66F5,
            uploadColor = 0xFF40A02B,
            successColor = 0xFF40A02B,
            warningColor = 0xFFDF8E1D,
            dangerColor = 0xFFD20F39
        ),
        QVantaThemePreset(
            id = "nord",
            name = "Nord",
            description = "Arctic bluish slate with frost cyan",
            isDark = true,
            canvas = 0xFF2E3440,
            surface = 0xFF272C36,
            card = 0xFF3B4252,
            border = 0xFF4C566A,
            textPrimary = 0xFFECEFF4,
            textSecondary = 0xFFD8DEE9,
            textMuted = 0xFF9AA7BC,
            accent = 0xFF88C0D0,
            accentMuted = 0xFF5E81AC,
            downloadColor = 0xFF88C0D0,
            uploadColor = 0xFFA3BE8C,
            successColor = 0xFFA3BE8C,
            warningColor = 0xFFEBCB8B,
            dangerColor = 0xFFBF616A
        ),
        QVantaThemePreset(
            id = "tokyo-night",
            name = "Tokyo Night",
            description = "Midnight indigo with neon periwinkle",
            isDark = true,
            canvas = 0xFF1A1B26,
            surface = 0xFF16161E,
            card = 0xFF24283B,
            border = 0xFF343A55,
            textPrimary = 0xFFC0CAF5,
            textSecondary = 0xFF9AA5CE,
            textMuted = 0xFF6B7399,
            accent = 0xFF7AA2F7,
            accentMuted = 0xFF3D59A1,
            downloadColor = 0xFF7DCFFF,
            uploadColor = 0xFF9ECE6A,
            successColor = 0xFF9ECE6A,
            warningColor = 0xFFE0AF68,
            dangerColor = 0xFFF7768E
        ),
        QVantaThemePreset(
            id = "dracula",
            name = "Dracula",
            description = "Classic purple-accent vampire dark theme",
            isDark = true,
            canvas = 0xFF282A36,
            surface = 0xFF21222C,
            card = 0xFF313444,
            border = 0xFF44475A,
            textPrimary = 0xFFF8F8F2,
            textSecondary = 0xFFBDC5E0,
            textMuted = 0xFF8A94B8,
            accent = 0xFFBD93F9,
            accentMuted = 0xFF7B57C9,
            downloadColor = 0xFF8BE9FD,
            uploadColor = 0xFF50FA7B,
            successColor = 0xFF50FA7B,
            warningColor = 0xFFF1FA8C,
            dangerColor = 0xFFFF5555
        ),
        QVantaThemePreset(
            id = "gruvbox-dark",
            name = "Gruvbox Dark",
            description = "Retro groove warm charcoal and amber",
            isDark = true,
            canvas = 0xFF282828,
            surface = 0xFF1D2021,
            card = 0xFF32302F,
            border = 0xFF504945,
            textPrimary = 0xFFEBDBB2,
            textSecondary = 0xFFBDAE93,
            textMuted = 0xFF928374,
            accent = 0xFFFABD2F,
            accentMuted = 0xFFD79921,
            downloadColor = 0xFF83A598,
            uploadColor = 0xFFB8BB26,
            successColor = 0xFFB8BB26,
            warningColor = 0xFFFABD2F,
            dangerColor = 0xFFFB4934
        ),
        QVantaThemePreset(
            id = "gruvbox-light",
            name = "Gruvbox Light",
            description = "Retro groove warm cream and rust",
            isDark = false,
            canvas = 0xFFF2E5BC,
            surface = 0xFFF9F5D7,
            card = 0xFFFBF1C7,
            border = 0xFFD5C4A1,
            textPrimary = 0xFF3C3836,
            textSecondary = 0xFF665C54,
            textMuted = 0xFF7C6F64,
            accent = 0xFFAF3A03,
            accentMuted = 0xFFD65D0E,
            downloadColor = 0xFF076678,
            uploadColor = 0xFF79740E,
            successColor = 0xFF79740E,
            warningColor = 0xFFB57614,
            dangerColor = 0xFF9D0006
        )
    )

    val defaultDark: QVantaThemePreset = all.first { it.id == "vanta-slate-dark" }
    val defaultLight: QVantaThemePreset = all.first { it.id == "vanta-slate-light" }

    fun findById(id: String?): QVantaThemePreset? =
        all.firstOrNull { it.id.equals(id, ignoreCase = true) }
}
