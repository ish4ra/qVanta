package io.github.ish4ra.qvanta.data

import android.content.Context
import io.github.ish4ra.qvanta.model.EngineSettings
import io.github.ish4ra.qvanta.model.RemoteServerProfile
import io.github.ish4ra.qvanta.model.SafetyGuardPolicy
import io.github.ish4ra.qvanta.theme.ProgressBarStyle
import io.github.ish4ra.qvanta.theme.QVantaThemeConfig
import io.github.ish4ra.qvanta.theme.ThemeMode
import kotlinx.serialization.encodeToString
import kotlinx.serialization.json.Json

class QVantaPreferences(context: Context) {
    private val prefs = context.getSharedPreferences("qvanta_prefs", Context.MODE_PRIVATE)
    private val json = Json { ignoreUnknownKeys = true; encodeDefaults = true }

    fun loadThemeConfig(): QVantaThemeConfig = QVantaThemeConfig(
        mode = ThemeMode.fromWireKey(prefs.getString("theme_mode", ThemeMode.AUTO_SYSTEM.wireKey)),
        fixedPresetId = prefs.getString("theme_fixed_id", "vanta-slate-dark") ?: "vanta-slate-dark",
        autoDarkPresetId = prefs.getString("theme_dark_id", "vanta-slate-dark") ?: "vanta-slate-dark",
        autoLightPresetId = prefs.getString("theme_light_id", "vanta-slate-light") ?: "vanta-slate-light",
        progressBarStyle = ProgressBarStyle.fromWireKey(prefs.getString("progress_style", "thin-line")),
        customAccentHex = prefs.getString("custom_accent_hex", null)
    )

    fun saveThemeConfig(config: QVantaThemeConfig) {
        prefs.edit()
            .putString("theme_mode", config.mode.wireKey)
            .putString("theme_fixed_id", config.fixedPresetId)
            .putString("theme_dark_id", config.autoDarkPresetId)
            .putString("theme_light_id", config.autoLightPresetId)
            .putString("progress_style", config.progressBarStyle.wireKey)
            .putString("custom_accent_hex", config.customAccentHex)
            .apply()
    }

    fun loadEngineSettings(): EngineSettings = EngineSettings(
        posixDiskIoForAndroid15 = prefs.getBoolean("posix_disk_io", true),
        enhancedPeerAutoBan = prefs.getBoolean("enhanced_peer_autoban", true),
        enableDht = prefs.getBoolean("enable_dht", true),
        enableLsd = prefs.getBoolean("enable_lsd", true),
        downloadLimitKiB = prefs.getInt("dl_limit_kib", 0),
        uploadLimitKiB = prefs.getInt("ul_limit_kib", 0),
        maxActiveDownloads = prefs.getInt("max_active_dl", 4),
        maxActiveSeeds = prefs.getInt("max_active_seeds", 4),
        safetyPolicy = SafetyGuardPolicy(
            vpnOnlyKillSwitch = prefs.getBoolean("guard_vpn_only", false),
            wifiOnly = prefs.getBoolean("guard_wifi_only", false),
            unmeteredOnly = prefs.getBoolean("guard_unmetered_only", false),
            chargingOnly = prefs.getBoolean("guard_charging_only", false),
            pauseBelowBatteryPercent = prefs.getInt("guard_min_battery", 15)
        )
    )

    fun saveEngineSettings(settings: EngineSettings) {
        prefs.edit()
            .putBoolean("posix_disk_io", settings.posixDiskIoForAndroid15)
            .putBoolean("enhanced_peer_autoban", settings.enhancedPeerAutoBan)
            .putBoolean("enable_dht", settings.enableDht)
            .putBoolean("enable_lsd", settings.enableLsd)
            .putInt("dl_limit_kib", settings.downloadLimitKiB)
            .putInt("ul_limit_kib", settings.uploadLimitKiB)
            .putInt("max_active_dl", settings.maxActiveDownloads)
            .putInt("max_active_seeds", settings.maxActiveSeeds)
            .putBoolean("guard_vpn_only", settings.safetyPolicy.vpnOnlyKillSwitch)
            .putBoolean("guard_wifi_only", settings.safetyPolicy.wifiOnly)
            .putBoolean("guard_unmetered_only", settings.safetyPolicy.unmeteredOnly)
            .putBoolean("guard_charging_only", settings.safetyPolicy.chargingOnly)
            .putInt("guard_min_battery", settings.safetyPolicy.pauseBelowBatteryPercent)
            .apply()
    }

    fun loadRemoteServers(): List<RemoteServerProfile> {
        val raw = prefs.getString("remote_servers_json", null) ?: return emptyList()
        return runCatching { json.decodeFromString<List<RemoteServerProfile>>(raw) }
            .getOrDefault(emptyList())
    }

    fun saveRemoteServers(servers: List<RemoteServerProfile>) {
        prefs.edit()
            .putString("remote_servers_json", json.encodeToString(servers))
            .apply()
    }

    fun isAutoCheckUpdatesEnabled(): Boolean =
        prefs.getBoolean("update_auto_check", true)

    fun setAutoCheckUpdatesEnabled(enabled: Boolean) {
        prefs.edit().putBoolean("update_auto_check", enabled).apply()
    }

    fun isBetaUpdateChannelEnabled(): Boolean {
        val current = io.github.ish4ra.qvanta.BuildConfig.VERSION_NAME.lowercase()
        val defaultBeta = current.contains("-alpha") || current.contains("-beta") || current.contains("-rc")
        return prefs.getBoolean("update_beta_channel", defaultBeta)
    }

    fun setBetaUpdateChannelEnabled(enabled: Boolean) {
        prefs.edit().putBoolean("update_beta_channel", enabled).apply()
    }

    fun getSkippedUpdateVersion(): String? =
        prefs.getString("update_skipped_version", null)

    fun setSkippedUpdateVersion(version: String?) {
        prefs.edit().putString("update_skipped_version", version).apply()
    }

    fun getLastUpdateCheckEpochMs(): Long =
        prefs.getLong("update_last_check_ms", 0L)

    fun setLastUpdateCheckEpochMs(epochMs: Long) {
        prefs.edit().putLong("update_last_check_ms", epochMs).apply()
    }
}
