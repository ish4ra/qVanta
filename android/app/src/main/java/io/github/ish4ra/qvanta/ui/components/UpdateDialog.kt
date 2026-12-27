package io.github.ish4ra.qvanta.ui.components

import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.heightIn
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.foundation.verticalScroll
import androidx.compose.material3.AlertDialog
import androidx.compose.material3.Button
import androidx.compose.material3.ButtonDefaults
import androidx.compose.material3.LinearProgressIndicator
import androidx.compose.material3.Text
import androidx.compose.material3.TextButton
import androidx.compose.runtime.Composable
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import io.github.ish4ra.qvanta.BuildConfig
import io.github.ish4ra.qvanta.model.ByteFormatter
import io.github.ish4ra.qvanta.theme.LocalQVantaTokens
import io.github.ish4ra.qvanta.update.AppUpdateInfo
import io.github.ish4ra.qvanta.update.UpdateUiState

@Composable
fun UpdateDialog(
    updateState: UpdateUiState,
    onDownload: () -> Unit,
    onInstall: () -> Unit,
    onSkipVersion: (String) -> Unit,
    onOpenGitHub: (String) -> Unit,
    onDismiss: () -> Unit
) {
    val tokens = LocalQVantaTokens.current
    val preset = tokens.preset

    val info: AppUpdateInfo = when (updateState) {
        is UpdateUiState.Available -> updateState.info
        is UpdateUiState.Downloading -> updateState.info
        is UpdateUiState.ReadyToInstall -> updateState.info
        is UpdateUiState.Error -> updateState.info ?: return
        else -> return
    }

    val badgeColor = if (info.isPrerelease) preset.warningTint() else tokens.accent
    val isDownloading = updateState is UpdateUiState.Downloading
    val isReady = updateState is UpdateUiState.ReadyToInstall

    AlertDialog(
        onDismissRequest = { if (!isDownloading) onDismiss() },
        containerColor = preset.surfaceColor(),
        titleContentColor = preset.textPrimaryColor(),
        textContentColor = preset.textSecondaryColor(),
        title = {
            Column(verticalArrangement = Arrangement.spacedBy(6.dp)) {
                Row(
                    verticalAlignment = Alignment.CenterVertically,
                    horizontalArrangement = Arrangement.spacedBy(8.dp)
                ) {
                    Text(
                        text = "Update v${info.version}",
                        fontSize = 18.sp,
                        fontWeight = FontWeight.Bold,
                        color = preset.textPrimaryColor()
                    )
                    Text(
                        text = if (info.isPrerelease) "Pre-release" else "Stable",
                        fontSize = 11.sp,
                        fontWeight = FontWeight.SemiBold,
                        color = badgeColor,
                        modifier = Modifier
                            .clip(RoundedCornerShape(8.dp))
                            .background(badgeColor.copy(alpha = 0.16f))
                            .border(1.dp, badgeColor.copy(alpha = 0.5f), RoundedCornerShape(8.dp))
                            .padding(horizontal = 8.dp, vertical = 2.dp)
                    )
                }
                val assetDetail = if (!info.assetName.isNullOrBlank()) {
                    "Current: v${BuildConfig.VERSION_NAME} → v${info.version} · ${ByteFormatter.formatBytes(info.assetSizeBytes)}"
                } else {
                    "Current: v${BuildConfig.VERSION_NAME} → v${info.version}"
                }
                Text(text = assetDetail, fontSize = 12.sp, color = preset.textSecondaryColor())
            }
        },
        text = {
            Column(
                modifier = Modifier.fillMaxWidth(),
                verticalArrangement = Arrangement.spacedBy(10.dp)
            ) {
                Column(
                    modifier = Modifier
                        .fillMaxWidth()
                        .heightIn(min = 90.dp, max = 220.dp)
                        .clip(RoundedCornerShape(12.dp))
                        .background(preset.cardColor())
                        .border(1.dp, preset.borderColor(), RoundedCornerShape(12.dp))
                        .verticalScroll(rememberScrollState())
                        .padding(12.dp)
                ) {
                    Text(
                        text = info.releaseNotes.ifBlank { "View full release notes on GitHub." },
                        fontSize = 12.5.sp,
                        color = preset.textPrimaryColor()
                    )
                }

                when (updateState) {
                    is UpdateUiState.Downloading -> {
                        Text(
                            text = if (updateState.totalBytes > 0L) {
                                "${updateState.status} (${ByteFormatter.formatBytes(updateState.downloadedBytes)} / ${ByteFormatter.formatBytes(updateState.totalBytes)})"
                            } else {
                                updateState.status
                            },
                            fontSize = 12.sp,
                            color = tokens.accent
                        )
                        if (updateState.totalBytes > 0L) {
                            val progress = (updateState.downloadedBytes.toFloat() / updateState.totalBytes.toFloat())
                                .coerceIn(0f, 1f)
                            LinearProgressIndicator(
                                progress = { progress },
                                modifier = Modifier.fillMaxWidth()
                            )
                        } else {
                            LinearProgressIndicator(modifier = Modifier.fillMaxWidth())
                        }
                    }
                    is UpdateUiState.ReadyToInstall -> {
                        Text(
                            text = if (updateState.sha256Verified) {
                                "SHA-256 verified. Ready to install ${info.assetName.orEmpty()}."
                            } else {
                                "Download complete. Ready to install."
                            },
                            fontSize = 12.5.sp,
                            fontWeight = FontWeight.Medium,
                            color = preset.successTint()
                        )
                    }
                    is UpdateUiState.Error -> {
                        Text(
                            text = updateState.message,
                            fontSize = 12.sp,
                            color = preset.warningTint()
                        )
                    }
                    else -> Unit
                }

                Row(
                    modifier = Modifier.fillMaxWidth(),
                    horizontalArrangement = Arrangement.SpaceBetween
                ) {
                    TextButton(
                        enabled = !isDownloading,
                        onClick = { onSkipVersion(info.version) }
                    ) {
                        Text("Skip Version", fontSize = 12.sp)
                    }
                    TextButton(onClick = { onOpenGitHub(info.htmlUrl) }) {
                        Text("Open GitHub", fontSize = 12.sp)
                    }
                }
            }
        },
        confirmButton = {
            Button(
                enabled = !isDownloading,
                onClick = {
                    when {
                        isReady -> onInstall()
                        info.assetUrl != null -> onDownload()
                        else -> onOpenGitHub(info.htmlUrl)
                    }
                },
                colors = ButtonDefaults.buttonColors(containerColor = tokens.accent)
            ) {
                Text(
                    when {
                        isReady -> "Install Update"
                        isDownloading -> "Downloading..."
                        info.assetUrl != null -> "Download & Install"
                        else -> "Open Release"
                    }
                )
            }
        },
        dismissButton = {
            if (!isDownloading) {
                TextButton(onClick = onDismiss) {
                    Text("Later")
                }
            }
        }
    )
}
