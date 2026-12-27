package io.github.ish4ra.qvanta.ui.screens

import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.clickable
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material.icons.Icons
import androidx.compose.material.icons.rounded.Add
import androidx.compose.material.icons.rounded.CheckCircle
import androidx.compose.material.icons.rounded.Computer
import androidx.compose.material.icons.rounded.Delete
import androidx.compose.material.icons.rounded.PhoneAndroid
import androidx.compose.material3.AlertDialog
import androidx.compose.material3.Button
import androidx.compose.material3.ButtonDefaults
import androidx.compose.material3.Checkbox
import androidx.compose.material3.ExperimentalMaterial3Api
import androidx.compose.material3.Icon
import androidx.compose.material3.IconButton
import androidx.compose.material3.ModalBottomSheet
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
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.text.input.PasswordVisualTransformation
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import io.github.ish4ra.qvanta.model.ActiveWorkspace
import io.github.ish4ra.qvanta.model.RemoteServerProfile
import io.github.ish4ra.qvanta.theme.LocalQVantaTokens

@OptIn(ExperimentalMaterial3Api::class)
@Composable
fun RemoteServersSheet(
    activeWorkspace: ActiveWorkspace,
    servers: List<RemoteServerProfile>,
    onSelectWorkspace: (ActiveWorkspace) -> Unit,
    onAddServer: (name: String, url: String, user: String, pass: String, trustSelfSigned: Boolean) -> Unit,
    onDeleteServer: (String) -> Unit,
    onDismiss: () -> Unit
) {
    val tokens = LocalQVantaTokens.current
    val preset = tokens.preset
    var showAddDialog by remember { mutableStateOf(false) }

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
                text = "Workspaces (Standalone + Remote)",
                fontSize = 18.sp,
                fontWeight = FontWeight.Bold,
                color = preset.textPrimaryColor()
            )
            Text(
                text = "Switch seamlessly between local libtorrent 2.x downloads and remote qVanta Desktop / qBittorrent WebUI servers.",
                fontSize = 12.sp,
                color = preset.textSecondaryColor()
            )

            // Standalone Local Engine Card
            val localSelected = activeWorkspace is ActiveWorkspace.Standalone
            Row(
                modifier = Modifier
                    .fillMaxWidth()
                    .clip(RoundedCornerShape(14.dp))
                    .background(preset.cardColor())
                    .border(
                        width = if (localSelected) 2.dp else 1.dp,
                        color = if (localSelected) tokens.accent else preset.borderColor(),
                        shape = RoundedCornerShape(14.dp)
                    )
                    .clickable {
                        onSelectWorkspace(ActiveWorkspace.Standalone)
                        onDismiss()
                    }
                    .padding(14.dp),
                verticalAlignment = Alignment.CenterVertically,
                horizontalArrangement = Arrangement.spacedBy(12.dp)
            ) {
                Icon(Icons.Rounded.PhoneAndroid, contentDescription = null, tint = tokens.accent)
                Column(modifier = Modifier.weight(1f)) {
                    Text(
                        text = "On This Device (Standalone)",
                        color = preset.textPrimaryColor(),
                        fontWeight = FontWeight.SemiBold,
                        fontSize = 14.sp
                    )
                    Text(
                        text = "Embedded libtorrent 2.x · Android 15 POSIX I/O · Enhanced Peer Filter",
                        color = preset.textSecondaryColor(),
                        fontSize = 11.5.sp
                    )
                }
                if (localSelected) {
                    Icon(Icons.Rounded.CheckCircle, contentDescription = "Active", tint = tokens.accent)
                }
            }

            // Saved Remote WebUI Servers
            for (srv in servers) {
                val selected = activeWorkspace is ActiveWorkspace.Remote && activeWorkspace.profile.id == srv.id
                Row(
                    modifier = Modifier
                        .fillMaxWidth()
                        .clip(RoundedCornerShape(14.dp))
                        .background(preset.cardColor())
                        .border(
                            width = if (selected) 2.dp else 1.dp,
                            color = if (selected) tokens.accent else preset.borderColor(),
                            shape = RoundedCornerShape(14.dp)
                        )
                        .clickable {
                            onSelectWorkspace(ActiveWorkspace.Remote(srv))
                            onDismiss()
                        }
                        .padding(horizontal = 14.dp, vertical = 10.dp),
                    verticalAlignment = Alignment.CenterVertically,
                    horizontalArrangement = Arrangement.spacedBy(12.dp)
                ) {
                    Icon(Icons.Rounded.Computer, contentDescription = null, tint = preset.uploadTint())
                    Column(modifier = Modifier.weight(1f)) {
                        Text(
                            text = srv.name,
                            color = preset.textPrimaryColor(),
                            fontWeight = FontWeight.SemiBold,
                            fontSize = 14.sp
                        )
                        Text(
                            text = "${srv.baseUrl} · ${srv.username}",
                            color = preset.textSecondaryColor(),
                            fontSize = 11.5.sp
                        )
                    }
                    if (selected) {
                        Icon(Icons.Rounded.CheckCircle, contentDescription = "Active", tint = tokens.accent)
                    }
                    IconButton(onClick = { onDeleteServer(srv.id) }) {
                        Icon(Icons.Rounded.Delete, contentDescription = "Delete", tint = preset.textMutedColor())
                    }
                }
            }

            Button(
                onClick = { showAddDialog = true },
                colors = ButtonDefaults.buttonColors(containerColor = tokens.accent),
                modifier = Modifier.fillMaxWidth()
            ) {
                Icon(Icons.Rounded.Add, contentDescription = null, modifier = Modifier.size(18.dp))
                Spacer(modifier = Modifier.size(6.dp))
                Text("Add qVanta Desktop / Seedbox Server")
            }

            Spacer(modifier = Modifier.height(14.dp))
        }
    }

    if (showAddDialog) {
        var name by remember { mutableStateOf("") }
        var url by remember { mutableStateOf("http://192.168.1.100:8080") }
        var username by remember { mutableStateOf("admin") }
        var password by remember { mutableStateOf("") }
        var trustSelfSigned by remember { mutableStateOf(false) }

        AlertDialog(
            onDismissRequest = { showAddDialog = false },
            title = { Text("Add Remote WebUI Server") },
            text = {
                Column(verticalArrangement = Arrangement.spacedBy(8.dp)) {
                    OutlinedTextField(
                        value = name,
                        onValueChange = { name = it },
                        label = { Text("Display Name (e.g. Home PC)") },
                        singleLine = true
                    )
                    OutlinedTextField(
                        value = url,
                        onValueChange = { url = it },
                        label = { Text("WebUI URL") },
                        singleLine = true
                    )
                    OutlinedTextField(
                        value = username,
                        onValueChange = { username = it },
                        label = { Text("Username") },
                        singleLine = true
                    )
                    OutlinedTextField(
                        value = password,
                        onValueChange = { password = it },
                        label = { Text("Password") },
                        singleLine = true,
                        visualTransformation = PasswordVisualTransformation()
                    )
                    Row(verticalAlignment = Alignment.CenterVertically) {
                        Checkbox(checked = trustSelfSigned, onCheckedChange = { trustSelfSigned = it })
                        Text("Trust self-signed HTTPS certificate", fontSize = 12.sp)
                    }
                }
            },
            confirmButton = {
                TextButton(
                    onClick = {
                        onAddServer(name, url, username, password, trustSelfSigned)
                        showAddDialog = false
                    }
                ) {
                    Text("Save")
                }
            },
            dismissButton = {
                TextButton(onClick = { showAddDialog = false }) { Text("Cancel") }
            }
        )
    }
}
