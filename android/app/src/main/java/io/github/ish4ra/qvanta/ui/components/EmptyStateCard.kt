package io.github.ish4ra.qvanta.ui.components

import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.ExperimentalLayoutApi
import androidx.compose.foundation.layout.FlowRow
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material.icons.Icons
import androidx.compose.material.icons.rounded.Add
import androidx.compose.material.icons.rounded.CloudQueue
import androidx.compose.material.icons.rounded.ColorLens
import androidx.compose.material.icons.rounded.FilterAltOff
import androidx.compose.material.icons.rounded.Link
import androidx.compose.material3.Button
import androidx.compose.material3.ButtonDefaults
import androidx.compose.material3.Icon
import androidx.compose.material3.OutlinedButton
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.text.style.TextAlign
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import io.github.ish4ra.qvanta.theme.LocalQVantaTokens

@OptIn(ExperimentalLayoutApi::class)
@Composable
fun EmptyStateCard(
    isFilteredEmpty: Boolean,
    workspaceTitle: String,
    onAddTorrentFile: () -> Unit,
    onAddMagnet: () -> Unit,
    onOpenRemoteServers: () -> Unit,
    onOpenThemeGallery: () -> Unit,
    onClearFilters: () -> Unit,
    modifier: Modifier = Modifier
) {
    val tokens = LocalQVantaTokens.current
    val preset = tokens.preset

    Column(
        modifier = modifier
            .fillMaxWidth()
            .clip(RoundedCornerShape(18.dp))
            .background(preset.cardColor())
            .border(1.dp, preset.borderColor(), RoundedCornerShape(18.dp))
            .padding(horizontal = 20.dp, vertical = 28.dp),
        horizontalAlignment = Alignment.CenterHorizontally
    ) {
        Box(
            modifier = Modifier
                .size(52.dp)
                .clip(RoundedCornerShape(15.dp))
                .background(tokens.accent.copy(alpha = 0.14f))
                .border(1.dp, tokens.accent.copy(alpha = 0.35f), RoundedCornerShape(15.dp)),
            contentAlignment = Alignment.Center
        ) {
            Icon(
                imageVector = if (isFilteredEmpty) Icons.Rounded.FilterAltOff else Icons.Rounded.Add,
                contentDescription = null,
                tint = tokens.accent,
                modifier = Modifier.size(28.dp)
            )
        }

        Spacer(modifier = Modifier.height(14.dp))

        Text(
            text = if (isFilteredEmpty) "No Matching Torrents" else "Ready on $workspaceTitle",
            color = preset.textPrimaryColor(),
            fontSize = 18.sp,
            fontWeight = FontWeight.Bold,
            textAlign = TextAlign.Center
        )

        Spacer(modifier = Modifier.height(6.dp))

        Text(
            text = if (isFilteredEmpty) {
                "No transfers match your active search query or status filter."
            } else {
                "Download directly with standalone libtorrent 2.x, or connect to your qVanta Desktop WebUI."
            },
            color = preset.textSecondaryColor(),
            fontSize = 13.sp,
            textAlign = TextAlign.Center
        )

        Spacer(modifier = Modifier.height(18.dp))

        if (isFilteredEmpty) {
            Button(
                onClick = onClearFilters,
                colors = ButtonDefaults.buttonColors(containerColor = tokens.accent)
            ) {
                Text("Clear Search & Filters")
            }
        } else {
            FlowRow(
                horizontalArrangement = Arrangement.spacedBy(8.dp, Alignment.CenterHorizontally),
                verticalArrangement = Arrangement.spacedBy(8.dp)
            ) {
                Button(
                    onClick = onAddMagnet,
                    colors = ButtonDefaults.buttonColors(containerColor = tokens.accent)
                ) {
                    Icon(Icons.Rounded.Link, contentDescription = null, modifier = Modifier.size(16.dp))
                    Spacer(modifier = Modifier.size(6.dp))
                    Text("Paste Magnet")
                }
                OutlinedButton(onClick = onAddTorrentFile) {
                    Icon(Icons.Rounded.Add, contentDescription = null, modifier = Modifier.size(16.dp))
                    Spacer(modifier = Modifier.size(6.dp))
                    Text("Add .torrent")
                }
                OutlinedButton(onClick = onOpenRemoteServers) {
                    Icon(Icons.Rounded.CloudQueue, contentDescription = null, modifier = Modifier.size(16.dp))
                    Spacer(modifier = Modifier.size(6.dp))
                    Text("Connect Desktop")
                }
                OutlinedButton(onClick = onOpenThemeGallery) {
                    Icon(Icons.Rounded.ColorLens, contentDescription = null, modifier = Modifier.size(16.dp))
                    Spacer(modifier = Modifier.size(6.dp))
                    Text("15 Themes")
                }
            }
        }
    }
}
