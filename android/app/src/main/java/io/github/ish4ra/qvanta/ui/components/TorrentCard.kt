package io.github.ish4ra.qvanta.ui.components

import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.clickable
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxHeight
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material.icons.Icons
import androidx.compose.material.icons.rounded.Pause
import androidx.compose.material.icons.rounded.PlayArrow
import androidx.compose.material3.Icon
import androidx.compose.material3.IconButton
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.text.style.TextOverflow
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import io.github.ish4ra.qvanta.model.ByteFormatter
import io.github.ish4ra.qvanta.model.TorrentItem
import io.github.ish4ra.qvanta.model.TorrentState
import io.github.ish4ra.qvanta.theme.LocalQVantaTokens
import io.github.ish4ra.qvanta.theme.ProgressBarStyle

@Composable
fun TorrentCard(
    torrent: TorrentItem,
    onClick: () -> Unit,
    onTogglePauseResume: () -> Unit,
    modifier: Modifier = Modifier
) {
    val tokens = LocalQVantaTokens.current
    val preset = tokens.preset

    val barColor = when (torrent.state) {
        TorrentState.SEEDING, TorrentState.COMPLETED -> preset.successTint()
        TorrentState.ERROR -> preset.dangerTint()
        TorrentState.PAUSED -> preset.textMutedColor()
        TorrentState.CHECKING, TorrentState.METADATA -> preset.warningTint()
        else -> tokens.accent
    }

    Column(
        modifier = modifier
            .fillMaxWidth()
            .clip(RoundedCornerShape(14.dp))
            .background(preset.cardColor())
            .border(1.dp, preset.borderColor(), RoundedCornerShape(14.dp))
            .clickable(onClick = onClick)
            .padding(horizontal = 14.dp, vertical = 12.dp)
    ) {
        Row(
            modifier = Modifier.fillMaxWidth(),
            verticalAlignment = Alignment.CenterVertically,
            horizontalArrangement = Arrangement.SpaceBetween
        ) {
            Column(modifier = Modifier.weight(1f)) {
                Text(
                    text = torrent.name,
                    color = preset.textPrimaryColor(),
                    fontSize = 14.sp,
                    fontWeight = FontWeight.SemiBold,
                    maxLines = 1,
                    overflow = TextOverflow.Ellipsis
                )
                Spacer(modifier = Modifier.height(3.dp))
                Row(horizontalArrangement = Arrangement.spacedBy(8.dp), verticalAlignment = Alignment.CenterVertically) {
                    Text(
                        text = torrent.state.label,
                        color = barColor,
                        fontSize = 11.sp,
                        fontWeight = FontWeight.SemiBold
                    )
                    Text(
                        text = "${ByteFormatter.formatBytes(torrent.downloadedBytes)} / ${ByteFormatter.formatBytes(torrent.totalSizeBytes)}",
                        color = preset.textSecondaryColor(),
                        fontSize = 11.sp
                    )
                    if (torrent.sequentialDownload) {
                        Text(
                            text = "SEQ",
                            color = tokens.accent,
                            fontSize = 10.sp,
                            fontWeight = FontWeight.Bold
                        )
                    }
                }
            }

            IconButton(
                onClick = onTogglePauseResume,
                modifier = Modifier.size(36.dp)
            ) {
                Icon(
                    imageVector = if (torrent.state == TorrentState.PAUSED) Icons.Rounded.PlayArrow else Icons.Rounded.Pause,
                    contentDescription = if (torrent.state == TorrentState.PAUSED) "Resume" else "Pause",
                    tint = preset.textPrimaryColor()
                )
            }
        }

        Spacer(modifier = Modifier.height(8.dp))

        // Progress bar adhering to Desktop's Thin-Line / Filled-Pill / Classic style
        val pct = (torrent.progress * 100f).coerceIn(0f, 100f)
        when (tokens.progressBarStyle) {
            ProgressBarStyle.THIN_LINE -> {
                Box(
                    modifier = Modifier
                        .fillMaxWidth()
                        .height(4.dp)
                        .clip(RoundedCornerShape(999.dp))
                        .background(preset.borderColor())
                ) {
                    Box(
                        modifier = Modifier
                            .fillMaxHeight()
                            .fillMaxWidth(torrent.progress.coerceIn(0f, 1f))
                            .clip(RoundedCornerShape(999.dp))
                            .background(barColor)
                    )
                }
            }
            ProgressBarStyle.FILLED_PILL -> {
                Box(
                    modifier = Modifier
                        .fillMaxWidth()
                        .height(18.dp)
                        .clip(RoundedCornerShape(999.dp))
                        .background(barColor.copy(alpha = 0.14f))
                        .border(1.dp, barColor.copy(alpha = 0.30f), RoundedCornerShape(999.dp)),
                    contentAlignment = Alignment.CenterStart
                ) {
                    Box(
                        modifier = Modifier
                            .fillMaxHeight()
                            .fillMaxWidth(torrent.progress.coerceIn(0f, 1f))
                            .clip(RoundedCornerShape(999.dp))
                            .background(barColor.copy(alpha = 0.42f))
                    )
                    Text(
                        text = String.format(java.util.Locale.US, "%.1f%%", pct),
                        color = preset.textPrimaryColor(),
                        fontSize = 10.sp,
                        fontWeight = FontWeight.Bold,
                        modifier = Modifier.padding(horizontal = 8.dp)
                    )
                }
            }
            ProgressBarStyle.CLASSIC -> {
                Box(
                    modifier = Modifier
                        .fillMaxWidth()
                        .height(8.dp)
                        .clip(RoundedCornerShape(4.dp))
                        .background(preset.surfaceColor())
                        .border(1.dp, preset.borderColor(), RoundedCornerShape(4.dp))
                ) {
                    Box(
                        modifier = Modifier
                            .fillMaxHeight()
                            .fillMaxWidth(torrent.progress.coerceIn(0f, 1f))
                            .background(barColor)
                    )
                }
            }
        }

        Spacer(modifier = Modifier.height(7.dp))

        Row(
            modifier = Modifier.fillMaxWidth(),
            horizontalArrangement = Arrangement.SpaceBetween
        ) {
            Text(
                text = String.format(
                    java.util.Locale.US,
                    "%.1f%% · ↓ %s · ↑ %s",
                    pct,
                    ByteFormatter.formatSpeed(torrent.downloadSpeedBytes),
                    ByteFormatter.formatSpeed(torrent.uploadSpeedBytes)
                ),
                color = preset.textSecondaryColor(),
                fontSize = 11.sp
            )
            Text(
                text = "S:${torrent.seeds} P:${torrent.peers} · ${ByteFormatter.formatEta(torrent.etaSeconds)}",
                color = preset.textMutedColor(),
                fontSize = 11.sp
            )
        }
    }
}
