package io.github.ish4ra.qvanta.model

import kotlinx.serialization.Serializable

enum class TorrentState(val label: String) {
    DOWNLOADING("Downloading"),
    SEEDING("Seeding"),
    PAUSED("Paused"),
    COMPLETED("Completed"),
    CHECKING("Checking"),
    METADATA("Metadata"),
    QUEUED("Queued"),
    STALLED("Stalled"),
    ERROR("Error");

    val isActive: Boolean
        get() = this == DOWNLOADING || this == SEEDING || this == METADATA || this == CHECKING
}

enum class TorrentFilter(val label: String) {
    ALL("All"),
    DOWNLOADING("Downloading"),
    SEEDING("Seeding"),
    PAUSED("Paused"),
    COMPLETED("Completed")
}

data class TorrentFileEntry(
    val index: Int,
    val name: String,
    val relativePath: String,
    val sizeBytes: Long,
    val downloadedBytes: Long,
    val priority: Int,
    val absolutePath: String? = null
) {
    val progress: Float
        get() = if (sizeBytes <= 0L) 1f else (downloadedBytes.toFloat() / sizeBytes.toFloat()).coerceIn(0f, 1f)

    val isMediaStreamable: Boolean
        get() {
            val lower = name.lowercase()
            return lower.endsWith(".mp4") ||
                lower.endsWith(".mkv") ||
                lower.endsWith(".webm") ||
                lower.endsWith(".avi") ||
                lower.endsWith(".mov") ||
                lower.endsWith(".m4v") ||
                lower.endsWith(".mp3") ||
                lower.endsWith(".flac") ||
                lower.endsWith(".ogg") ||
                lower.endsWith(".opus")
        }
}

data class TorrentPeerEntry(
    val ip: String,
    val client: String,
    val downSpeedBytes: Long,
    val upSpeedBytes: Long,
    val progress: Float,
    val flaggedByEnhancedFilter: Boolean = false
)

data class TorrentItem(
    val id: String,
    val name: String,
    val state: TorrentState,
    val progress: Float,
    val totalSizeBytes: Long,
    val downloadedBytes: Long,
    val uploadedBytes: Long,
    val downloadSpeedBytes: Long,
    val uploadSpeedBytes: Long,
    val etaSeconds: Long,
    val ratio: Double,
    val seeds: Int,
    val peers: Int,
    val savePath: String,
    val sequentialDownload: Boolean = false,
    val firstLastPiecePriority: Boolean = false,
    val addedEpochSeconds: Long = 0L,
    val piecesCompletedBitmask: List<Boolean> = emptyList(),
    val trackers: List<String> = emptyList(),
    val files: List<TorrentFileEntry> = emptyList(),
    val connectedPeers: List<TorrentPeerEntry> = emptyList(),
    val errorMessage: String? = null
)

data class SpeedSample(
    val timestampMs: Long,
    val downloadBytesPerSec: Long,
    val uploadBytesPerSec: Long
)

@Serializable
data class RemoteServerProfile(
    val id: String,
    val name: String,
    val baseUrl: String,
    val username: String = "admin",
    val password: String = "",
    val trustSelfSignedCerts: Boolean = false
)

sealed interface ActiveWorkspace {
    data object Standalone : ActiveWorkspace
    data class Remote(val profile: RemoteServerProfile) : ActiveWorkspace

    val title: String
        get() = when (this) {
            is Standalone -> "On This Device"
            is Remote -> profile.name
        }

    val isStandalone: Boolean
        get() = this is Standalone
}

data class SafetyGuardPolicy(
    val vpnOnlyKillSwitch: Boolean = false,
    val wifiOnly: Boolean = false,
    val unmeteredOnly: Boolean = false,
    val chargingOnly: Boolean = false,
    val pauseBelowBatteryPercent: Int = 15
)

data class EngineSettings(
    val posixDiskIoForAndroid15: Boolean = true,
    val enhancedPeerAutoBan: Boolean = true,
    val enableDht: Boolean = true,
    val enableLsd: Boolean = true,
    val downloadLimitKiB: Int = 0,
    val uploadLimitKiB: Int = 0,
    val maxActiveDownloads: Int = 4,
    val maxActiveSeeds: Int = 4,
    val safetyPolicy: SafetyGuardPolicy = SafetyGuardPolicy()
)

object ByteFormatter {
    fun formatBytes(bytes: Long): String {
        if (bytes < 0L) return "0 B"
        val units = arrayOf("B", "KiB", "MiB", "GiB", "TiB")
        var value = bytes.toDouble()
        var idx = 0
        while (value >= 1024.0 && idx < units.lastIndex) {
            value /= 1024.0
            idx++
        }
        return if (idx == 0) "${bytes} B" else String.format(java.util.Locale.US, "%.1f %s", value, units[idx])
    }

    fun formatSpeed(bytesPerSec: Long): String = "${formatBytes(bytesPerSec.coerceAtLeast(0L))}/s"

    fun formatEta(seconds: Long): String {
        if (seconds < 0L || seconds >= 8_640_000L) return "∞"
        if (seconds == 0L) return "Done"
        val hours = seconds / 3600
        val minutes = (seconds % 3600) / 60
        val secs = seconds % 60
        return when {
            hours >= 24 -> "${hours / 24}d ${hours % 24}h"
            hours > 0 -> "${hours}h ${minutes}m"
            minutes > 0 -> "${minutes}m ${secs}s"
            else -> "${secs}s"
        }
    }
}
