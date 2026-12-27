package io.github.ish4ra.qvanta.ui.screens

import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.ExperimentalLayoutApi
import androidx.compose.foundation.layout.FlowRow
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.heightIn
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.lazy.LazyColumn
import androidx.compose.foundation.lazy.items
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material.icons.Icons
import androidx.compose.material.icons.rounded.Delete
import androidx.compose.material.icons.rounded.Pause
import androidx.compose.material.icons.rounded.PlayArrow
import androidx.compose.material.icons.rounded.PlayCircle
import androidx.compose.material.icons.rounded.Refresh
import androidx.compose.material.icons.rounded.Shield
import androidx.compose.material3.AlertDialog
import androidx.compose.material3.Button
import androidx.compose.material3.ButtonDefaults
import androidx.compose.material3.Checkbox
import androidx.compose.material3.ExperimentalMaterial3Api
import androidx.compose.material3.FilterChip
import androidx.compose.material3.Icon
import androidx.compose.material3.IconButton
import androidx.compose.material3.ModalBottomSheet
import androidx.compose.material3.OutlinedButton
import androidx.compose.material3.Text
import androidx.compose.material3.TextButton
import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableIntStateOf
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.text.style.TextOverflow
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import io.github.ish4ra.qvanta.model.ByteFormatter
import io.github.ish4ra.qvanta.model.TorrentFileEntry
import io.github.ish4ra.qvanta.model.TorrentItem
import io.github.ish4ra.qvanta.model.TorrentState
import io.github.ish4ra.qvanta.theme.LocalQVantaTokens
import io.github.ish4ra.qvanta.ui.components.PiecesBar

@OptIn(ExperimentalMaterial3Api::class, ExperimentalLayoutApi::class)
@Composable
fun TorrentDetailSheet(
    torrent: TorrentItem,
    isStandalone: Boolean,
    onDismiss: () -> Unit,
    onPause: () -> Unit,
    onResume: () -> Unit,
    onRecheck: () -> Unit,
    onToggleSequential: () -> Unit,
    onRemove: (deleteFiles: Boolean) -> Unit,
    onToggleFile: (fileIndex: Int, enabled: Boolean) -> Unit,
    onStreamFile: (TorrentFileEntry) -> Unit
) {
    val tokens = LocalQVantaTokens.current
    val preset = tokens.preset
    var selectedTab by remember { mutableIntStateOf(0) }
    var confirmRemove by remember { mutableStateOf(false) }

    ModalBottomSheet(
        onDismissRequest = onDismiss,
        containerColor = preset.surfaceColor(),
        contentColor = preset.textPrimaryColor()
    ) {
        Column(
            modifier = Modifier
                .fillMaxWidth()
                .padding(horizontal = 16.dp, vertical = 6.dp),
            verticalArrangement = Arrangement.spacedBy(10.dp)
        ) {
            Text(
                text = torrent.name,
                color = preset.textPrimaryColor(),
                fontSize = 16.sp,
                fontWeight = FontWeight.Bold,
                maxLines = 2,
                overflow = TextOverflow.Ellipsis
            )

            PiecesBar(
                piecesCompleted = torrent.piecesCompletedBitmask,
                fallbackProgress = torrent.progress
            )

            // Quick Actions Row
            FlowRow(
                horizontalArrangement = Arrangement.spacedBy(8.dp),
                verticalArrangement = Arrangement.spacedBy(6.dp)
            ) {
                if (torrent.state == TorrentState.PAUSED) {
                    Button(
                        onClick = onResume,
                        colors = ButtonDefaults.buttonColors(containerColor = tokens.accent)
                    ) {
                        Icon(Icons.Rounded.PlayArrow, contentDescription = null, modifier = Modifier.size(16.dp))
                        Spacer(modifier = Modifier.size(4.dp))
                        Text("Resume")
                    }
                } else {
                    OutlinedButton(onClick = onPause) {
                        Icon(Icons.Rounded.Pause, contentDescription = null, modifier = Modifier.size(16.dp))
                        Spacer(modifier = Modifier.size(4.dp))
                        Text("Pause")
                    }
                }
                OutlinedButton(onClick = onToggleSequential) {
                    Text(if (torrent.sequentialDownload) "Seq: ON" else "Seq: OFF")
                }
                OutlinedButton(onClick = onRecheck) {
                    Icon(Icons.Rounded.Refresh, contentDescription = null, modifier = Modifier.size(16.dp))
                    Spacer(modifier = Modifier.size(4.dp))
                    Text("Recheck")
                }
                OutlinedButton(onClick = { confirmRemove = true }) {
                    Icon(
                        Icons.Rounded.Delete,
                        contentDescription = null,
                        tint = preset.dangerTint(),
                        modifier = Modifier.size(16.dp)
                    )
                    Spacer(modifier = Modifier.size(4.dp))
                    Text("Remove", color = preset.dangerTint())
                }
            }

            // Tabs: Overview / Files / Peers / Trackers
            Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                listOf(
                    "Overview",
                    "Files (${torrent.files.size})",
                    "Peers (${torrent.connectedPeers.size})",
                    "Trackers (${torrent.trackers.size})"
                ).forEachIndexed { idx, label ->
                    FilterChip(
                        selected = selectedTab == idx,
                        onClick = { selectedTab = idx },
                        label = { Text(label, fontSize = 11.5.sp) }
                    )
                }
            }

            when (selectedTab) {
                0 -> {
                    Column(
                        modifier = Modifier
                            .fillMaxWidth()
                            .clip(RoundedCornerShape(12.dp))
                            .background(preset.cardColor())
                            .border(1.dp, preset.borderColor(), RoundedCornerShape(12.dp))
                            .padding(12.dp),
                        verticalArrangement = Arrangement.spacedBy(6.dp)
                    ) {
                        DetailRow("Status", torrent.state.label)
                        DetailRow(
                            "Progress",
                            String.format(java.util.Locale.US, "%.2f%%", torrent.progress * 100f)
                        )
                        DetailRow(
                            "Downloaded",
                            "${ByteFormatter.formatBytes(torrent.downloadedBytes)} / ${ByteFormatter.formatBytes(torrent.totalSizeBytes)}"
                        )
                        DetailRow("Uploaded", ByteFormatter.formatBytes(torrent.uploadedBytes))
                        DetailRow("Ratio", String.format(java.util.Locale.US, "%.2f", torrent.ratio))
                        DetailRow(
                            "Speeds",
                            "↓ ${ByteFormatter.formatSpeed(torrent.downloadSpeedBytes)} · ↑ ${ByteFormatter.formatSpeed(torrent.uploadSpeedBytes)}"
                        )
                        DetailRow("Swarm", "${torrent.seeds} seeds · ${torrent.peers} peers")
                        DetailRow("Save Path", torrent.savePath.ifBlank { "Default" })
                        DetailRow("Info Hash", torrent.id)
                        if (!torrent.errorMessage.isNullOrBlank()) {
                            DetailRow("Error", torrent.errorMessage)
                        }
                    }
                }
                1 -> {
                    if (torrent.files.isEmpty()) {
                        Text(
                            text = if (isStandalone) "Metadata not loaded yet." else "File browsing available in Standalone mode.",
                            color = preset.textMutedColor(),
                            fontSize = 12.5.sp
                        )
                    } else {
                        LazyColumn(
                            modifier = Modifier
                                .fillMaxWidth()
                                .heightIn(max = 280.dp),
                            verticalArrangement = Arrangement.spacedBy(6.dp)
                        ) {
                            items(torrent.files, key = { it.index }) { entry ->
                                Row(
                                    modifier = Modifier
                                        .fillMaxWidth()
                                        .clip(RoundedCornerShape(10.dp))
                                        .background(preset.cardColor())
                                        .border(1.dp, preset.borderColor(), RoundedCornerShape(10.dp))
                                        .padding(horizontal = 8.dp, vertical = 6.dp),
                                    verticalAlignment = Alignment.CenterVertically
                                ) {
                                    Checkbox(
                                        checked = entry.priority > 0,
                                        onCheckedChange = { checked -> onToggleFile(entry.index, checked) }
                                    )
                                    Column(modifier = Modifier.weight(1f)) {
                                        Text(
                                            text = entry.name,
                                            color = preset.textPrimaryColor(),
                                            fontSize = 12.5.sp,
                                            maxLines = 1,
                                            overflow = TextOverflow.Ellipsis
                                        )
                                        Text(
                                            text = "${ByteFormatter.formatBytes(entry.downloadedBytes)} / ${ByteFormatter.formatBytes(entry.sizeBytes)} (${(entry.progress * 100).toInt()}%)",
                                            color = preset.textSecondaryColor(),
                                            fontSize = 11.sp
                                        )
                                    }
                                    if (isStandalone && entry.isMediaStreamable) {
                                        IconButton(onClick = { onStreamFile(entry) }) {
                                            Icon(
                                                imageVector = Icons.Rounded.PlayCircle,
                                                contentDescription = "Stream sequentially",
                                                tint = tokens.accent
                                            )
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
                2 -> {
                    if (torrent.connectedPeers.isEmpty()) {
                        Text(
                            text = "No connected peers right now.",
                            color = preset.textMutedColor(),
                            fontSize = 12.5.sp
                        )
                    } else {
                        LazyColumn(
                            modifier = Modifier
                                .fillMaxWidth()
                                .heightIn(max = 280.dp),
                            verticalArrangement = Arrangement.spacedBy(6.dp)
                        ) {
                            items(torrent.connectedPeers) { peer ->
                                Row(
                                    modifier = Modifier
                                        .fillMaxWidth()
                                        .clip(RoundedCornerShape(10.dp))
                                        .background(preset.cardColor())
                                        .border(1.dp, preset.borderColor(), RoundedCornerShape(10.dp))
                                        .padding(horizontal = 12.dp, vertical = 8.dp),
                                    verticalAlignment = Alignment.CenterVertically,
                                    horizontalArrangement = Arrangement.SpaceBetween
                                ) {
                                    Column(modifier = Modifier.weight(1f)) {
                                        Row(verticalAlignment = Alignment.CenterVertically, horizontalArrangement = Arrangement.spacedBy(6.dp)) {
                                            Text(
                                                text = peer.client,
                                                color = preset.textPrimaryColor(),
                                                fontSize = 12.5.sp,
                                                fontWeight = FontWeight.SemiBold,
                                                maxLines = 1,
                                                overflow = TextOverflow.Ellipsis
                                            )
                                            if (peer.flaggedByEnhancedFilter) {
                                                Icon(
                                                    imageVector = Icons.Rounded.Shield,
                                                    contentDescription = "Flagged leecher",
                                                    tint = preset.dangerTint(),
                                                    modifier = Modifier.size(14.dp)
                                                )
                                            }
                                        }
                                        Text(
                                            text = peer.ip,
                                            color = preset.textMutedColor(),
                                            fontSize = 11.sp
                                        )
                                    }
                                    Text(
                                        text = "↓ ${ByteFormatter.formatSpeed(peer.downSpeedBytes)} · ↑ ${ByteFormatter.formatSpeed(peer.upSpeedBytes)}",
                                        color = preset.textSecondaryColor(),
                                        fontSize = 11.sp
                                    )
                                }
                            }
                        }
                    }
                }
                3 -> {
                    if (torrent.trackers.isEmpty()) {
                        Text(
                            text = "Trackerless / DHT swarm.",
                            color = preset.textMutedColor(),
                            fontSize = 12.5.sp
                        )
                    } else {
                        LazyColumn(
                            modifier = Modifier
                                .fillMaxWidth()
                                .heightIn(max = 240.dp),
                            verticalArrangement = Arrangement.spacedBy(6.dp)
                        ) {
                            items(torrent.trackers) { url ->
                                Text(
                                    text = url,
                                    color = preset.textSecondaryColor(),
                                    fontSize = 11.5.sp,
                                    modifier = Modifier
                                        .fillMaxWidth()
                                        .clip(RoundedCornerShape(8.dp))
                                        .background(preset.cardColor())
                                        .padding(10.dp)
                                )
                            }
                        }
                    }
                }
            }

            Spacer(modifier = Modifier.height(16.dp))
        }
    }

    if (confirmRemove) {
        AlertDialog(
            onDismissRequest = { confirmRemove = false },
            title = { Text("Remove Torrent") },
            text = { Text("Remove \"${torrent.name}\" from the transfer list?") },
            confirmButton = {
                TextButton(
                    onClick = {
                        confirmRemove = false
                        onDismiss()
                        onRemove(true)
                    }
                ) {
                    Text("Delete + Files", color = preset.dangerTint())
                }
            },
            dismissButton = {
                Row {
                    TextButton(onClick = { confirmRemove = false }) { Text("Cancel") }
                    TextButton(
                        onClick = {
                            confirmRemove = false
                            onDismiss()
                            onRemove(false)
                        }
                    ) {
                        Text("Remove Only")
                    }
                }
            }
        )
    }
}

@Composable
private fun DetailRow(label: String, value: String) {
    val preset = LocalQVantaTokens.current.preset
    Row(
        modifier = Modifier.fillMaxWidth(),
        horizontalArrangement = Arrangement.SpaceBetween
    ) {
        Text(text = label, color = preset.textMutedColor(), fontSize = 12.sp)
        Text(
            text = value,
            color = preset.textPrimaryColor(),
            fontSize = 12.sp,
            fontWeight = FontWeight.Medium,
            maxLines = 1,
            overflow = TextOverflow.Ellipsis,
            modifier = Modifier.padding(start = 12.dp)
        )
    }
}
