package io.github.ish4ra.qvanta.ui.screens

import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.foundation.verticalScroll
import androidx.compose.material3.Button
import androidx.compose.material3.ButtonDefaults
import androidx.compose.material3.ExperimentalMaterial3Api
import androidx.compose.material3.ModalBottomSheet
import androidx.compose.material3.Slider
import androidx.compose.material3.Switch
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import io.github.ish4ra.qvanta.BuildConfig
import io.github.ish4ra.qvanta.model.EngineSettings
import io.github.ish4ra.qvanta.theme.LocalQVantaTokens

@OptIn(ExperimentalMaterial3Api::class)
@Composable
fun SettingsSheet(
    settings: EngineSettings,
    bannedPeersCount: Int,
    autoCheckUpdates: Boolean,
    betaUpdateChannel: Boolean,
    updateStatusSummary: String?,
    isCheckingUpdates: Boolean,
    onUpdateSettings: (EngineSettings) -> Unit,
    onToggleAutoCheckUpdates: (Boolean) -> Unit,
    onToggleBetaUpdateChannel: (Boolean) -> Unit,
    onCheckForUpdates: () -> Unit,
    onOpenSupport: () -> Unit,
    onDismiss: () -> Unit
) {
    val tokens = LocalQVantaTokens.current
    val preset = tokens.preset

    ModalBottomSheet(
        onDismissRequest = onDismiss,
        containerColor = preset.surfaceColor(),
        contentColor = preset.textPrimaryColor()
    ) {
        Column(
            modifier = Modifier
                .fillMaxWidth()
                .verticalScroll(rememberScrollState())
                .padding(horizontal = 16.dp, vertical = 6.dp),
            verticalArrangement = Arrangement.spacedBy(12.dp)
        ) {
            Text(
                text = "Engine & Network Safety",
                fontSize = 18.sp,
                fontWeight = FontWeight.Bold,
                color = preset.textPrimaryColor()
            )

            SettingsGroup("Network & Battery Kill-Switch") {
                ToggleRow(
                    title = "VPN-Only Kill-Switch",
                    subtitle = "Automatically pause all local transfers if VPN disconnects",
                    checked = settings.safetyPolicy.vpnOnlyKillSwitch,
                    onCheckedChange = {
                        onUpdateSettings(settings.copy(safetyPolicy = settings.safetyPolicy.copy(vpnOnlyKillSwitch = it)))
                    }
                )
                ToggleRow(
                    title = "Wi-Fi / Ethernet Only",
                    subtitle = "Pause transfers automatically on mobile data",
                    checked = settings.safetyPolicy.wifiOnly,
                    onCheckedChange = {
                        onUpdateSettings(settings.copy(safetyPolicy = settings.safetyPolicy.copy(wifiOnly = it)))
                    }
                )
                ToggleRow(
                    title = "Unmetered Networks Only",
                    subtitle = "Pause transfers on metered Wi-Fi or hotspots",
                    checked = settings.safetyPolicy.unmeteredOnly,
                    onCheckedChange = {
                        onUpdateSettings(settings.copy(safetyPolicy = settings.safetyPolicy.copy(unmeteredOnly = it)))
                    }
                )
                ToggleRow(
                    title = "Charging Only",
                    subtitle = "Only run active transfers while plugged in",
                    checked = settings.safetyPolicy.chargingOnly,
                    onCheckedChange = {
                        onUpdateSettings(settings.copy(safetyPolicy = settings.safetyPolicy.copy(chargingOnly = it)))
                    }
                )
                Column(modifier = Modifier.fillMaxWidth().padding(top = 4.dp)) {
                    Text(
                        text = "Auto-pause below battery: ${settings.safetyPolicy.pauseBelowBatteryPercent}%",
                        color = preset.textPrimaryColor(),
                        fontSize = 13.sp,
                        fontWeight = FontWeight.Medium
                    )
                    Slider(
                        value = settings.safetyPolicy.pauseBelowBatteryPercent.toFloat(),
                        onValueChange = { pct ->
                            onUpdateSettings(
                                settings.copy(
                                    safetyPolicy = settings.safetyPolicy.copy(pauseBelowBatteryPercent = pct.toInt())
                                )
                            )
                        },
                        valueRange = 0f..50f,
                        steps = 9
                    )
                }
            }

            SettingsGroup("libtorrent 2.x & Enhanced Peer Intelligence") {
                ToggleRow(
                    title = "Enhanced Leecher Auto-Ban",
                    subtitle = "Auto-ban known leecher clients via live ip_filter ($bannedPeersCount banned this session)",
                    checked = settings.enhancedPeerAutoBan,
                    onCheckedChange = { onUpdateSettings(settings.copy(enhancedPeerAutoBan = it)) }
                )
                ToggleRow(
                    title = "Android 15+ POSIX Disk I/O",
                    subtitle = "Prevents FUSE mmap crashes on modern Android storage (recommended)",
                    checked = settings.posixDiskIoForAndroid15,
                    onCheckedChange = { onUpdateSettings(settings.copy(posixDiskIoForAndroid15 = it)) }
                )
                ToggleRow(
                    title = "Enable DHT",
                    subtitle = "Decentralized peer discovery without trackers",
                    checked = settings.enableDht,
                    onCheckedChange = { onUpdateSettings(settings.copy(enableDht = it)) }
                )
                ToggleRow(
                    title = "Enable Local Service Discovery (LSD)",
                    subtitle = "Find peers on your local Wi-Fi / LAN",
                    checked = settings.enableLsd,
                    onCheckedChange = { onUpdateSettings(settings.copy(enableLsd = it)) }
                )
            }

            SettingsGroup("App Updates") {
                if (BuildConfig.ENABLE_IN_APP_UPDATER) {
                    ToggleRow(
                        title = "Automatically Check for Updates",
                        subtitle = "Check GitHub Releases on launch with SHA-256 verification",
                        checked = autoCheckUpdates,
                        onCheckedChange = onToggleAutoCheckUpdates
                    )
                    ToggleRow(
                        title = "Include Beta / Pre-Release Builds",
                        subtitle = "Receive beta previews ahead of stable releases",
                        checked = betaUpdateChannel,
                        onCheckedChange = onToggleBetaUpdateChannel
                    )
                    if (!updateStatusSummary.isNullOrBlank()) {
                        Text(
                            text = updateStatusSummary,
                            color = tokens.accent,
                            fontSize = 12.sp,
                            fontWeight = FontWeight.Medium
                        )
                    }
                    Button(
                        enabled = !isCheckingUpdates,
                        onClick = onCheckForUpdates,
                        colors = ButtonDefaults.buttonColors(containerColor = tokens.accent),
                        modifier = Modifier.fillMaxWidth()
                    ) {
                        Text(if (isCheckingUpdates) "Checking GitHub Releases..." else "Check for Updates Now")
                    }
                } else {
                    Text(
                        text = "This F-Droid build receives updates directly through your F-Droid / IzzyOnDroid app store.",
                        color = preset.textSecondaryColor(),
                        fontSize = 12.sp
                    )
                }
            }

            Button(
                onClick = {
                    onDismiss()
                    onOpenSupport()
                },
                colors = ButtonDefaults.buttonColors(containerColor = tokens.accent),
                modifier = Modifier.fillMaxWidth()
            ) {
                Text("Support qVanta (GitHub Sponsors · Ko-fi · Patreon)")
            }

            Text(
                text = "qVanta Android ${BuildConfig.VERSION_NAME} (${BuildConfig.DISTRIBUTION_CHANNEL}) · 100% FOSS (GPL-2.0-or-later) · Zero Play Services",
                color = preset.textMutedColor(),
                fontSize = 11.sp
            )

            Spacer(modifier = Modifier.height(16.dp))
        }
    }
}

@Composable
private fun SettingsGroup(title: String, content: @Composable () -> Unit) {
    val preset = LocalQVantaTokens.current.preset
    Column(
        modifier = Modifier
            .fillMaxWidth()
            .clip(RoundedCornerShape(14.dp))
            .background(preset.cardColor())
            .border(1.dp, preset.borderColor(), RoundedCornerShape(14.dp))
            .padding(14.dp),
        verticalArrangement = Arrangement.spacedBy(10.dp)
    ) {
        Text(
            text = title,
            color = LocalQVantaTokens.current.accent,
            fontSize = 12.sp,
            fontWeight = FontWeight.Bold
        )
        content()
    }
}

@Composable
private fun ToggleRow(
    title: String,
    subtitle: String,
    checked: Boolean,
    onCheckedChange: (Boolean) -> Unit
) {
    val preset = LocalQVantaTokens.current.preset
    Row(
        modifier = Modifier.fillMaxWidth(),
        verticalAlignment = Alignment.CenterVertically,
        horizontalArrangement = Arrangement.SpaceBetween
    ) {
        Column(modifier = Modifier.weight(1f).padding(end = 10.dp)) {
            Text(text = title, color = preset.textPrimaryColor(), fontSize = 13.5.sp, fontWeight = FontWeight.Medium)
            Text(text = subtitle, color = preset.textSecondaryColor(), fontSize = 11.5.sp)
        }
        Switch(checked = checked, onCheckedChange = onCheckedChange)
    }
}
