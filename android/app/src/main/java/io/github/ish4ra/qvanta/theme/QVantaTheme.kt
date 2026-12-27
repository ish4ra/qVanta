package io.github.ish4ra.qvanta.theme

import androidx.compose.foundation.isSystemInDarkTheme
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.darkColorScheme
import androidx.compose.material3.lightColorScheme
import androidx.compose.runtime.Composable
import androidx.compose.runtime.CompositionLocalProvider
import androidx.compose.runtime.staticCompositionLocalOf
import androidx.compose.ui.graphics.Color

data class QVantaResolvedTokens(
    val preset: QVantaThemePreset,
    val accent: Color,
    val progressBarStyle: ProgressBarStyle
)

val LocalQVantaTokens = staticCompositionLocalOf {
    QVantaResolvedTokens(
        preset = QVantaThemePresets.defaultDark,
        accent = QVantaThemePresets.defaultDark.accentColor(),
        progressBarStyle = ProgressBarStyle.THIN_LINE
    )
}

@Composable
fun QVantaTheme(
    config: QVantaThemeConfig,
    content: @Composable () -> Unit
) {
    val systemDark = isSystemInDarkTheme()
    val preset = config.resolvePreset(systemDark)
    val accentOverrideLong = QVantaThemeProfileJson.parseHexColorLong(config.customAccentHex)
    val accentColor = accentOverrideLong?.let { Color(it) } ?: preset.accentColor()

    val colorScheme = if (preset.isDark) {
        darkColorScheme(
            primary = accentColor,
            onPrimary = Color(0xFF081210),
            secondary = preset.uploadTint(),
            background = preset.canvasColor(),
            onBackground = preset.textPrimaryColor(),
            surface = preset.surfaceColor(),
            onSurface = preset.textPrimaryColor(),
            surfaceVariant = preset.cardColor(),
            onSurfaceVariant = preset.textSecondaryColor(),
            outline = preset.borderColor(),
            error = preset.dangerTint()
        )
    } else {
        lightColorScheme(
            primary = accentColor,
            onPrimary = Color.White,
            secondary = preset.uploadTint(),
            background = preset.canvasColor(),
            onBackground = preset.textPrimaryColor(),
            surface = preset.surfaceColor(),
            onSurface = preset.textPrimaryColor(),
            surfaceVariant = preset.cardColor(),
            onSurfaceVariant = preset.textSecondaryColor(),
            outline = preset.borderColor(),
            error = preset.dangerTint()
        )
    }

    val tokens = QVantaResolvedTokens(
        preset = preset,
        accent = accentColor,
        progressBarStyle = config.progressBarStyle
    )

    CompositionLocalProvider(LocalQVantaTokens provides tokens) {
        MaterialTheme(
            colorScheme = colorScheme,
            content = content
        )
    }
}
