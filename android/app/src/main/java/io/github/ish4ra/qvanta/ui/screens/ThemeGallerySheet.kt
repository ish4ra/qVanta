package io.github.ish4ra.qvanta.ui.screens

import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.clickable
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.heightIn
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.lazy.grid.GridCells
import androidx.compose.foundation.lazy.grid.LazyVerticalGrid
import androidx.compose.foundation.lazy.grid.items
import androidx.compose.foundation.shape.CircleShape
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material3.AlertDialog
import androidx.compose.material3.ExperimentalMaterial3Api
import androidx.compose.material3.FilterChip
import androidx.compose.material3.ModalBottomSheet
import androidx.compose.material3.OutlinedButton
import androidx.compose.material3.OutlinedTextField
import androidx.compose.material3.Text
import androidx.compose.material3.TextButton
import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.platform.LocalClipboardManager
import androidx.compose.ui.text.AnnotatedString
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.text.style.TextOverflow
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import io.github.ish4ra.qvanta.theme.LocalQVantaTokens
import io.github.ish4ra.qvanta.theme.ProgressBarStyle
import io.github.ish4ra.qvanta.theme.QVantaThemeConfig
import io.github.ish4ra.qvanta.theme.QVantaThemePresets
import io.github.ish4ra.qvanta.theme.ThemeMode

@OptIn(ExperimentalMaterial3Api::class)
@Composable
fun ThemeGallerySheet(
    config: QVantaThemeConfig,
    onSelectAuto: () -> Unit,
    onSelectPreset: (String) -> Unit,
    onSelectProgressStyle: (ProgressBarStyle) -> Unit,
    onSelectCustomAccent: (String?) -> Unit,
    onExportJson: () -> String,
    onImportJson: (String) -> Boolean,
    onNotify: (String) -> Unit,
    onDismiss: () -> Unit
) {
    val tokens = LocalQVantaTokens.current
    val preset = tokens.preset
    val clipboard = LocalClipboardManager.current
    var showImportDialog by remember { mutableStateOf(false) }
    var importText by remember { mutableStateOf("") }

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
            Row(
                modifier = Modifier.fillMaxWidth(),
                horizontalArrangement = Arrangement.SpaceBetween,
                verticalAlignment = Alignment.CenterVertically
            ) {
                Column {
                    Text(
                        text = "15 Horizon Live Themes",
                        fontSize = 18.sp,
                        fontWeight = FontWeight.Bold,
                        color = preset.textPrimaryColor()
                    )
                    Text(
                        text = "Zero-restart parity with qVanta Desktop & WebUI",
                        fontSize = 12.sp,
                        color = preset.textSecondaryColor()
                    )
                }
                FilterChip(
                    selected = config.mode == ThemeMode.AUTO_SYSTEM,
                    onClick = onSelectAuto,
                    label = { Text("Auto OS") }
                )
            }

            // Progress Bar Style row
            Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                ProgressBarStyle.entries.forEach { style ->
                    FilterChip(
                        selected = config.progressBarStyle == style,
                        onClick = { onSelectProgressStyle(style) },
                        label = { Text(style.label, fontSize = 11.5.sp) }
                    )
                }
            }

            // Custom Accent quick swatches
            Row(
                verticalAlignment = Alignment.CenterVertically,
                horizontalArrangement = Arrangement.spacedBy(8.dp)
            ) {
                Text("Accent:", color = preset.textMutedColor(), fontSize = 12.sp)
                val swatches = listOf<Pair<String?, Color>>(
                    null to preset.accentColor(),
                    "#52C3AF" to Color(0xFF52C3AF),
                    "#22D399" to Color(0xFF22D399),
                    "#1F8BFF" to Color(0xFF1F8BFF),
                    "#CBA6F7" to Color(0xFFCBA6F7),
                    "#FABD2F" to Color(0xFFFABD2F),
                    "#FF424D" to Color(0xFFFF424D)
                )
                swatches.forEach { (hex, col) ->
                    val selected = config.customAccentHex.equals(hex, ignoreCase = true)
                    Box(
                        modifier = Modifier
                            .size(22.dp)
                            .clip(CircleShape)
                            .background(col)
                            .border(
                                width = if (selected) 2.5.dp else 1.dp,
                                color = if (selected) preset.textPrimaryColor() else preset.borderColor(),
                                shape = CircleShape
                            )
                            .clickable { onSelectCustomAccent(hex) }
                    )
                }
            }

            // 15-Preset Swatch Grid
            LazyVerticalGrid(
                columns = GridCells.Fixed(2),
                modifier = Modifier
                    .fillMaxWidth()
                    .heightIn(max = 310.dp),
                horizontalArrangement = Arrangement.spacedBy(8.dp),
                verticalArrangement = Arrangement.spacedBy(8.dp)
            ) {
                items(QVantaThemePresets.all, key = { it.id }) { item ->
                    val isSelected = config.mode == ThemeMode.FIXED_PRESET && config.fixedPresetId == item.id
                    Column(
                        modifier = Modifier
                            .clip(RoundedCornerShape(12.dp))
                            .background(item.canvasColor())
                            .border(
                                width = if (isSelected) 2.dp else 1.dp,
                                color = if (isSelected) item.accentColor() else item.borderColor(),
                                shape = RoundedCornerShape(12.dp)
                            )
                            .clickable { onSelectPreset(item.id) }
                            .padding(10.dp),
                        verticalArrangement = Arrangement.spacedBy(6.dp)
                    ) {
                        Row(
                            modifier = Modifier.fillMaxWidth(),
                            horizontalArrangement = Arrangement.SpaceBetween,
                            verticalAlignment = Alignment.CenterVertically
                        ) {
                            Text(
                                text = item.name,
                                color = item.textPrimaryColor(),
                                fontSize = 12.sp,
                                fontWeight = FontWeight.SemiBold,
                                maxLines = 1,
                                overflow = TextOverflow.Ellipsis,
                                modifier = Modifier.weight(1f)
                            )
                            Spacer(
                                modifier = Modifier
                                    .size(10.dp)
                                    .clip(CircleShape)
                                    .background(item.accentColor())
                            )
                        }
                        Box(
                            modifier = Modifier
                                .fillMaxWidth()
                                .height(4.dp)
                                .clip(RoundedCornerShape(999.dp))
                                .background(item.borderColor())
                        ) {
                            Box(
                                modifier = Modifier
                                    .fillMaxWidth(0.68f)
                                    .height(4.dp)
                                    .clip(RoundedCornerShape(999.dp))
                                    .background(item.accentColor())
                            )
                        }
                    }
                }
            }

            // Desktop JSON Theme Profile Export / Import
            Row(
                modifier = Modifier.fillMaxWidth(),
                horizontalArrangement = Arrangement.spacedBy(8.dp)
            ) {
                OutlinedButton(
                    onClick = {
                        val exported = onExportJson()
                        clipboard.setText(AnnotatedString(exported))
                        onNotify("Copied Desktop-compatible Theme JSON to clipboard")
                    },
                    modifier = Modifier.weight(1f)
                ) {
                    Text("Copy JSON Profile", fontSize = 12.sp)
                }
                OutlinedButton(
                    onClick = {
                        importText = clipboard.getText()?.text.orEmpty()
                        showImportDialog = true
                    },
                    modifier = Modifier.weight(1f)
                ) {
                    Text("Import Desktop JSON", fontSize = 12.sp)
                }
            }

            Spacer(modifier = Modifier.height(14.dp))
        }
    }

    if (showImportDialog) {
        AlertDialog(
            onDismissRequest = { showImportDialog = false },
            title = { Text("Import qVanta Theme JSON") },
            text = {
                OutlinedTextField(
                    value = importText,
                    onValueChange = { importText = it },
                    minLines = 5,
                    maxLines = 9,
                    placeholder = { Text("Paste JSON exported from qVanta Desktop...") }
                )
            },
            confirmButton = {
                TextButton(
                    onClick = {
                        if (onImportJson(importText)) {
                            showImportDialog = false
                        }
                    }
                ) {
                    Text("Import")
                }
            },
            dismissButton = {
                TextButton(onClick = { showImportDialog = false }) { Text("Cancel") }
            }
        )
    }
}
