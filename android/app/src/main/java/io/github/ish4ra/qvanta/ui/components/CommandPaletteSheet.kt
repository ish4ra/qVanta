package io.github.ish4ra.qvanta.ui.components

import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.clickable
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.heightIn
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.lazy.LazyColumn
import androidx.compose.foundation.lazy.items
import androidx.compose.foundation.shape.CircleShape
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material.icons.Icons
import androidx.compose.material.icons.rounded.Search
import androidx.compose.material3.ExperimentalMaterial3Api
import androidx.compose.material3.Icon
import androidx.compose.material3.ModalBottomSheet
import androidx.compose.material3.OutlinedTextField
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.text.style.TextOverflow
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import io.github.ish4ra.qvanta.theme.LocalQVantaTokens

data class QuickCommandItem(
    val id: String,
    val title: String,
    val subtitle: String,
    val category: String,
    val swatchColor: Color,
    val onExecute: () -> Unit
)

/**
 * Mobile equivalent of qVanta Desktop/WebUI's `Ctrl+K` Quick Command Palette.
 */
@OptIn(ExperimentalMaterial3Api::class)
@Composable
fun CommandPaletteSheet(
    commands: List<QuickCommandItem>,
    onDismiss: () -> Unit
) {
    val tokens = LocalQVantaTokens.current
    val preset = tokens.preset
    var query by remember { mutableStateOf("") }

    val filtered = remember(commands, query) {
        val q = query.trim().lowercase()
        if (q.isEmpty()) {
            commands
        } else {
            val parts = q.split(Regex("\\s+"))
            commands.filter { item ->
                val hay = "${item.title} ${item.subtitle} ${item.category}".lowercase()
                parts.all { hay.contains(it) }
            }
        }
    }

    ModalBottomSheet(
        onDismissRequest = onDismiss,
        containerColor = preset.surfaceColor(),
        contentColor = preset.textPrimaryColor()
    ) {
        Column(
            modifier = Modifier
                .fillMaxWidth()
                .padding(horizontal = 16.dp, vertical = 6.dp)
        ) {
            Text(
                text = "Quick Command Sheet",
                fontSize = 17.sp,
                fontWeight = FontWeight.Bold,
                color = preset.textPrimaryColor()
            )
            Spacer(modifier = Modifier.height(10.dp))

            OutlinedTextField(
                value = query,
                onValueChange = { query = it },
                modifier = Modifier.fillMaxWidth(),
                singleLine = true,
                placeholder = { Text("Search torrents, 15 themes, servers, actions...") },
                leadingIcon = { Icon(Icons.Rounded.Search, contentDescription = null) },
                shape = RoundedCornerShape(12.dp)
            )

            Spacer(modifier = Modifier.height(10.dp))

            LazyColumn(
                modifier = Modifier
                    .fillMaxWidth()
                    .heightIn(max = 420.dp),
                verticalArrangement = Arrangement.spacedBy(6.dp)
            ) {
                items(filtered, key = { it.id }) { cmd ->
                    Row(
                        modifier = Modifier
                            .fillMaxWidth()
                            .clip(RoundedCornerShape(12.dp))
                            .background(preset.cardColor())
                            .border(1.dp, preset.borderColor(), RoundedCornerShape(12.dp))
                            .clickable {
                                onDismiss()
                                cmd.onExecute()
                            }
                            .padding(horizontal = 12.dp, vertical = 10.dp),
                        verticalAlignment = Alignment.CenterVertically,
                        horizontalArrangement = Arrangement.spacedBy(10.dp)
                    ) {
                        Spacer(
                            modifier = Modifier
                                .size(12.dp)
                                .clip(CircleShape)
                                .background(cmd.swatchColor)
                        )
                        Column(modifier = Modifier.weight(1f)) {
                            Text(
                                text = cmd.title,
                                color = preset.textPrimaryColor(),
                                fontSize = 13.5.sp,
                                fontWeight = FontWeight.SemiBold,
                                maxLines = 1,
                                overflow = TextOverflow.Ellipsis
                            )
                            Text(
                                text = cmd.subtitle,
                                color = preset.textSecondaryColor(),
                                fontSize = 11.5.sp,
                                maxLines = 1,
                                overflow = TextOverflow.Ellipsis
                            )
                        }
                        Text(
                            text = cmd.category,
                            color = preset.textMutedColor(),
                            fontSize = 10.5.sp,
                            fontWeight = FontWeight.Medium
                        )
                    }
                }
            }
            Spacer(modifier = Modifier.height(20.dp))
        }
    }
}
