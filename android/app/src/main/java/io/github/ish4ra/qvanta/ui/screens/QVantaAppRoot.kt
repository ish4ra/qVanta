package io.github.ish4ra.qvanta.ui.screens

import android.content.Intent
import android.net.Uri
import androidx.activity.compose.rememberLauncherForActivityResult
import androidx.activity.result.contract.ActivityResultContracts
import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.clickable
import androidx.compose.foundation.horizontalScroll
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.PaddingValues
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.lazy.LazyColumn
import androidx.compose.foundation.lazy.items
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material.icons.Icons
import androidx.compose.material.icons.rounded.Add
import androidx.compose.material.icons.rounded.Bolt
import androidx.compose.material.icons.rounded.CloudQueue
import androidx.compose.material.icons.rounded.ColorLens
import androidx.compose.material.icons.rounded.Favorite
import androidx.compose.material.icons.rounded.Link
import androidx.compose.material.icons.rounded.PhoneAndroid
import androidx.compose.material.icons.rounded.Search
import androidx.compose.material.icons.rounded.Settings
import androidx.compose.material.icons.rounded.SystemUpdate
import androidx.compose.material.icons.rounded.Warning
import androidx.compose.material3.AlertDialog
import androidx.compose.material3.ExperimentalMaterial3Api
import androidx.compose.material3.FilterChip
import androidx.compose.material3.FloatingActionButton
import androidx.compose.material3.Icon
import androidx.compose.material3.IconButton
import androidx.compose.material3.OutlinedTextField
import androidx.compose.material3.Scaffold
import androidx.compose.material3.SnackbarHost
import androidx.compose.material3.SnackbarHostState
import androidx.compose.material3.Text
import androidx.compose.material3.TextButton
import androidx.compose.material3.TopAppBar
import androidx.compose.material3.TopAppBarDefaults
import androidx.compose.runtime.Composable
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.platform.LocalClipboardManager
import androidx.compose.ui.platform.LocalContext
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import io.github.ish4ra.qvanta.BuildConfig
import io.github.ish4ra.qvanta.model.ActiveWorkspace
import io.github.ish4ra.qvanta.model.TorrentFilter
import io.github.ish4ra.qvanta.model.TorrentState
import io.github.ish4ra.qvanta.theme.LocalQVantaTokens
import io.github.ish4ra.qvanta.theme.QVantaThemePresets
import io.github.ish4ra.qvanta.ui.components.CommandPaletteSheet
import io.github.ish4ra.qvanta.ui.components.EmptyStateCard
import io.github.ish4ra.qvanta.ui.components.QVantaSupportChannels
import io.github.ish4ra.qvanta.ui.components.QuickCommandItem
import io.github.ish4ra.qvanta.ui.components.SpeedGraphCard
import io.github.ish4ra.qvanta.ui.components.SupportSheet
import io.github.ish4ra.qvanta.ui.components.TorrentCard
import io.github.ish4ra.qvanta.ui.components.UpdateDialog
import io.github.ish4ra.qvanta.update.UpdateUiState
import io.github.ish4ra.qvanta.viewmodel.QVantaUiState
import io.github.ish4ra.qvanta.viewmodel.QVantaViewModel

@OptIn(ExperimentalMaterial3Api::class)
@Composable
fun QVantaAppRoot(
    uiState: QVantaUiState,
    viewModel: QVantaViewModel
) {
    val tokens = LocalQVantaTokens.current
    val preset = tokens.preset
    val context = LocalContext.current
    val clipboard = LocalClipboardManager.current
    val snackbarHostState = remember { SnackbarHostState() }

    var showMagnetDialog by remember { mutableStateOf(false) }
    var magnetInput by remember { mutableStateOf("") }
    var showCommandPalette by remember { mutableStateOf(false) }
    var showThemeGallery by remember { mutableStateOf(false) }
    var showRemoteServers by remember { mutableStateOf(false) }
    var showSettings by remember { mutableStateOf(false) }
    var showSupport by remember { mutableStateOf(false) }
    var selectedTorrentId by remember { mutableStateOf<String?>(null) }

    val torrentFilePicker = rememberLauncherForActivityResult(
        contract = ActivityResultContracts.OpenDocument()
    ) { uri: Uri? ->
        if (uri != null) {
            viewModel.addTorrentFromUri(uri)
        }
    }

    LaunchedEffect(uiState.snackbarMessage) {
        val msg = uiState.snackbarMessage ?: return@LaunchedEffect
        snackbarHostState.showSnackbar(msg)
        viewModel.consumeSnackbar()
    }

    val openAddMagnet = {
        val clip = clipboard.getText()?.text.orEmpty()
        magnetInput = if (clip.startsWith("magnet:?", ignoreCase = true)) clip else ""
        showMagnetDialog = true
    }

    Scaffold(
        containerColor = preset.canvasColor(),
        snackbarHost = { SnackbarHost(snackbarHostState) },
        topBar = {
            TopAppBar(
                colors = TopAppBarDefaults.topAppBarColors(
                    containerColor = preset.canvasColor(),
                    titleContentColor = preset.textPrimaryColor()
                ),
                title = {
                    Row(
                        verticalAlignment = Alignment.CenterVertically,
                        horizontalArrangement = Arrangement.spacedBy(8.dp),
                        modifier = Modifier
                            .clip(RoundedCornerShape(10.dp))
                            .clickable { showRemoteServers = true }
                            .padding(horizontal = 6.dp, vertical = 4.dp)
                    ) {
                        Icon(
                            imageVector = if (uiState.workspace.isStandalone) Icons.Rounded.PhoneAndroid else Icons.Rounded.CloudQueue,
                            contentDescription = null,
                            tint = tokens.accent,
                            modifier = Modifier.size(18.dp)
                        )
                        Column {
                            Text("qVanta", fontSize = 17.sp, fontWeight = FontWeight.ExtraBold)
                            Text(
                                text = uiState.workspace.title,
                                fontSize = 11.sp,
                                color = tokens.accent,
                                fontWeight = FontWeight.Medium
                            )
                        }
                    }
                },
                actions = {
                    IconButton(onClick = { showCommandPalette = true }) {
                        Icon(Icons.Rounded.Bolt, contentDescription = "Quick Command Palette", tint = tokens.accent)
                    }
                    IconButton(onClick = { showThemeGallery = true }) {
                        Icon(Icons.Rounded.ColorLens, contentDescription = "15 Themes", tint = preset.textPrimaryColor())
                    }
                    IconButton(onClick = { showSupport = true }) {
                        Icon(Icons.Rounded.Favorite, contentDescription = "Support qVanta", tint = Color(0xFFEA4AAA))
                    }
                    IconButton(onClick = { showSettings = true }) {
                        Icon(Icons.Rounded.Settings, contentDescription = "Settings", tint = preset.textPrimaryColor())
                    }
                }
            )
        },
        floatingActionButton = {
            Row(horizontalArrangement = Arrangement.spacedBy(10.dp)) {
                FloatingActionButton(
                    onClick = { torrentFilePicker.launch(arrayOf("application/x-bittorrent", "*/*")) },
                    containerColor = preset.cardColor(),
                    contentColor = preset.textPrimaryColor()
                ) {
                    Icon(Icons.Rounded.Add, contentDescription = "Add .torrent file")
                }
                FloatingActionButton(
                    onClick = openAddMagnet,
                    containerColor = tokens.accent,
                    contentColor = if (preset.isDark) Color(0xFF081210) else Color.White
                ) {
                    Icon(Icons.Rounded.Link, contentDescription = "Add Magnet Link")
                }
            }
        }
    ) { innerPadding ->
        LazyColumn(
            modifier = Modifier
                .fillMaxSize()
                .padding(innerPadding),
            contentPadding = PaddingValues(start = 14.dp, end = 14.dp, top = 4.dp, bottom = 92.dp),
            verticalArrangement = Arrangement.spacedBy(10.dp)
        ) {
            val availableUpdate = when (val st = uiState.updateState) {
                is UpdateUiState.Available -> st.info
                is UpdateUiState.Downloading -> st.info
                is UpdateUiState.ReadyToInstall -> st.info
                else -> null
            }
            if (availableUpdate != null) {
                item(key = "update_banner") {
                    Row(
                        modifier = Modifier
                            .fillMaxWidth()
                            .clip(RoundedCornerShape(12.dp))
                            .background(tokens.accent.copy(alpha = 0.14f))
                            .border(1.dp, tokens.accent.copy(alpha = 0.55f), RoundedCornerShape(12.dp))
                            .clickable { viewModel.openUpdateDialog() }
                            .padding(horizontal = 12.dp, vertical = 10.dp),
                        verticalAlignment = Alignment.CenterVertically,
                        horizontalArrangement = Arrangement.spacedBy(10.dp)
                    ) {
                        Icon(
                            imageVector = Icons.Rounded.SystemUpdate,
                            contentDescription = null,
                            tint = tokens.accent,
                            modifier = Modifier.size(20.dp)
                        )
                        Column(modifier = Modifier.weight(1f)) {
                            Text(
                                text = "Update Available · v${availableUpdate.version}",
                                color = preset.textPrimaryColor(),
                                fontSize = 13.sp,
                                fontWeight = FontWeight.Bold
                            )
                            Text(
                                text = if (uiState.updateState is UpdateUiState.ReadyToInstall) {
                                    "SHA-256 verified · Tap to install now"
                                } else {
                                    "Tap to view changelog & download verified APK"
                                },
                                color = preset.textSecondaryColor(),
                                fontSize = 11.5.sp
                            )
                        }
                    }
                }
            }

            if (!uiState.statusBanner.isNullOrBlank()) {
                item(key = "status_banner") {
                    Row(
                        modifier = Modifier
                            .fillMaxWidth()
                            .clip(RoundedCornerShape(12.dp))
                            .background(preset.warningTint().copy(alpha = 0.14f))
                            .border(1.dp, preset.warningTint().copy(alpha = 0.45f), RoundedCornerShape(12.dp))
                            .padding(horizontal = 12.dp, vertical = 10.dp),
                        verticalAlignment = Alignment.CenterVertically,
                        horizontalArrangement = Arrangement.spacedBy(8.dp)
                    ) {
                        Icon(
                            imageVector = Icons.Rounded.Warning,
                            contentDescription = null,
                            tint = preset.warningTint(),
                            modifier = Modifier.size(18.dp)
                        )
                        Text(
                            text = uiState.statusBanner,
                            color = preset.textPrimaryColor(),
                            fontSize = 12.5.sp,
                            fontWeight = FontWeight.Medium
                        )
                    }
                }
            }

            item(key = "speed_graph") {
                SpeedGraphCard(
                    downloadSpeedBytes = uiState.downloadSpeedBytes,
                    uploadSpeedBytes = uiState.uploadSpeedBytes,
                    history = uiState.speedHistory,
                    dhtNodes = uiState.dhtNodes,
                    bannedPeersCount = uiState.bannedPeersCount,
                    isStandalone = uiState.workspace.isStandalone,
                    remoteVersion = uiState.remoteServerVersion
                )
            }

            item(key = "search_and_filters") {
                Column(verticalArrangement = Arrangement.spacedBy(8.dp)) {
                    OutlinedTextField(
                        value = uiState.searchQuery,
                        onValueChange = { viewModel.setSearchQuery(it) },
                        modifier = Modifier.fillMaxWidth(),
                        singleLine = true,
                        placeholder = { Text("Filter transfers...") },
                        leadingIcon = { Icon(Icons.Rounded.Search, contentDescription = null) },
                        shape = RoundedCornerShape(12.dp)
                    )
                    Row(
                        modifier = Modifier
                            .fillMaxWidth()
                            .horizontalScroll(rememberScrollState()),
                        horizontalArrangement = Arrangement.spacedBy(8.dp)
                    ) {
                        TorrentFilter.entries.forEach { f ->
                            FilterChip(
                                selected = uiState.filter == f,
                                onClick = { viewModel.setFilter(f) },
                                label = { Text(f.label, fontSize = 12.sp) }
                            )
                        }
                    }
                }
            }

            val visible = uiState.visibleTorrents
            if (visible.isEmpty()) {
                item(key = "empty_state") {
                    EmptyStateCard(
                        isFilteredEmpty = uiState.torrents.isNotEmpty(),
                        workspaceTitle = uiState.workspace.title,
                        onAddTorrentFile = { torrentFilePicker.launch(arrayOf("application/x-bittorrent", "*/*")) },
                        onAddMagnet = openAddMagnet,
                        onOpenRemoteServers = { showRemoteServers = true },
                        onOpenThemeGallery = { showThemeGallery = true },
                        onClearFilters = { viewModel.clearSearchAndFilters() }
                    )
                }
            } else {
                items(visible, key = { it.id }) { torrent ->
                    TorrentCard(
                        torrent = torrent,
                        onClick = { selectedTorrentId = torrent.id },
                        onTogglePauseResume = {
                            if (torrent.state == TorrentState.PAUSED) {
                                viewModel.resumeTorrent(torrent.id)
                            } else {
                                viewModel.pauseTorrent(torrent.id)
                            }
                        }
                    )
                }
            }
        }
    }

    // Add Magnet Dialog
    if (showMagnetDialog) {
        AlertDialog(
            onDismissRequest = { showMagnetDialog = false },
            title = { Text("Add Magnet URI") },
            text = {
                OutlinedTextField(
                    value = magnetInput,
                    onValueChange = { magnetInput = it },
                    modifier = Modifier.fillMaxWidth(),
                    minLines = 3,
                    maxLines = 6,
                    placeholder = { Text("magnet:?xt=urn:btih:...") }
                )
            },
            confirmButton = {
                TextButton(
                    onClick = {
                        viewModel.addMagnet(magnetInput)
                        showMagnetDialog = false
                    }
                ) {
                    Text("Download")
                }
            },
            dismissButton = {
                TextButton(onClick = { showMagnetDialog = false }) { Text("Cancel") }
            }
        )
    }

    // Torrent Detail Sheet
    val selectedTorrent = selectedTorrentId?.let { id -> uiState.torrents.firstOrNull { it.id == id } }
    if (selectedTorrent != null) {
        TorrentDetailSheet(
            torrent = selectedTorrent,
            isStandalone = uiState.workspace.isStandalone,
            onDismiss = { selectedTorrentId = null },
            onPause = { viewModel.pauseTorrent(selectedTorrent.id) },
            onResume = { viewModel.resumeTorrent(selectedTorrent.id) },
            onRecheck = { viewModel.recheckTorrent(selectedTorrent.id) },
            onToggleSequential = { viewModel.toggleSequential(selectedTorrent.id) },
            onRemove = { deleteFiles -> viewModel.removeTorrent(selectedTorrent.id, deleteFiles) },
            onToggleFile = { fileIndex, enabled -> viewModel.setFileEnabled(selectedTorrent.id, fileIndex, enabled) },
            onStreamFile = { entry ->
                val intent = viewModel.streamFileExternally(selectedTorrent.id, entry)
                if (intent != null) {
                    runCatching { context.startActivity(Intent.createChooser(intent, "Stream with player")) }
                        .onFailure { viewModel.showMessage("No external video/audio player installed") }
                }
            }
        )
    }

    // Quick Command Sheet (Mobile Ctrl+K)
    if (showCommandPalette) {
        val commands = buildList {
            add(
                QuickCommandItem(
                    id = "act:magnet",
                    title = "Add Magnet Link",
                    subtitle = "Paste magnet URI into ${uiState.workspace.title}",
                    category = "Action",
                    swatchColor = tokens.accent,
                    onExecute = openAddMagnet
                )
            )
            add(
                QuickCommandItem(
                    id = "act:file",
                    title = "Add .torrent File",
                    subtitle = "Pick a .torrent file from device storage",
                    category = "Action",
                    swatchColor = tokens.accent,
                    onExecute = { torrentFilePicker.launch(arrayOf("application/x-bittorrent", "*/*")) }
                )
            )
            add(
                QuickCommandItem(
                    id = "act:pause-all",
                    title = "Pause All Transfers",
                    subtitle = "Pause every torrent in ${uiState.workspace.title}",
                    category = "Action",
                    swatchColor = preset.warningTint(),
                    onExecute = { viewModel.pauseAll() }
                )
            )
            add(
                QuickCommandItem(
                    id = "act:resume-all",
                    title = "Resume All Transfers",
                    subtitle = "Resume every torrent in ${uiState.workspace.title}",
                    category = "Action",
                    swatchColor = preset.successTint(),
                    onExecute = { viewModel.resumeAll() }
                )
            )
            add(
                QuickCommandItem(
                    id = "ws:standalone",
                    title = "Switch to Standalone Engine",
                    subtitle = "On This Device · libtorrent 2.x",
                    category = "Workspace",
                    swatchColor = tokens.accent,
                    onExecute = { viewModel.selectWorkspace(ActiveWorkspace.Standalone) }
                )
            )
            uiState.remoteServers.forEach { srv ->
                add(
                    QuickCommandItem(
                        id = "ws:${srv.id}",
                        title = "Connect Remote: ${srv.name}",
                        subtitle = srv.baseUrl,
                        category = "Workspace",
                        swatchColor = preset.uploadTint(),
                        onExecute = { viewModel.selectWorkspace(ActiveWorkspace.Remote(srv)) }
                    )
                )
            }
            uiState.torrents.forEach { t ->
                add(
                    QuickCommandItem(
                        id = "tor:${t.id}",
                        title = t.name,
                        subtitle = "${t.state.label} · ${(t.progress * 100).toInt()}%",
                        category = "Torrent",
                        swatchColor = tokens.accent,
                        onExecute = { selectedTorrentId = t.id }
                    )
                )
            }
            QVantaThemePresets.all.forEach { theme ->
                add(
                    QuickCommandItem(
                        id = "theme:${theme.id}",
                        title = "Theme: ${theme.name}",
                        subtitle = theme.description,
                        category = "Theme",
                        swatchColor = theme.accentColor(),
                        onExecute = { viewModel.selectFixedPreset(theme.id) }
                    )
                )
            }
            if (BuildConfig.ENABLE_IN_APP_UPDATER) {
                add(
                    QuickCommandItem(
                        id = "act:check-updates",
                        title = "Check for qVanta Updates",
                        subtitle = "Verify newer GitHub Releases (current: v${BuildConfig.VERSION_NAME})",
                        category = "Action",
                        swatchColor = tokens.accent,
                        onExecute = { viewModel.checkForUpdates(userInitiated = true) }
                    )
                )
            }
            QVantaSupportChannels.all.forEach { ch ->
                add(
                    QuickCommandItem(
                        id = "support:${ch.id}",
                        title = "Support on ${ch.name}",
                        subtitle = ch.subtitle,
                        category = "Support",
                        swatchColor = Color(ch.colorHex),
                        onExecute = {
                            runCatching { context.startActivity(Intent(Intent.ACTION_VIEW, Uri.parse(ch.url))) }
                        }
                    )
                )
            }
        }
        CommandPaletteSheet(commands = commands, onDismiss = { showCommandPalette = false })
    }

    if (showThemeGallery) {
        ThemeGallerySheet(
            config = uiState.themeConfig,
            onSelectAuto = { viewModel.enableAutoSystemTheme() },
            onSelectPreset = { viewModel.selectFixedPreset(it) },
            onSelectProgressStyle = { viewModel.setProgressBarStyle(it) },
            onSelectCustomAccent = { viewModel.setCustomAccentHex(it) },
            onExportJson = { viewModel.exportThemeJson() },
            onImportJson = { viewModel.importThemeJson(it) },
            onNotify = { viewModel.showMessage(it) },
            onDismiss = { showThemeGallery = false }
        )
    }

    if (showRemoteServers) {
        RemoteServersSheet(
            activeWorkspace = uiState.workspace,
            servers = uiState.remoteServers,
            onSelectWorkspace = { viewModel.selectWorkspace(it) },
            onAddServer = { n, u, usr, pwd, trust ->
                viewModel.addOrUpdateRemoteServer(n, u, usr, pwd, trust)
            },
            onDeleteServer = { viewModel.deleteRemoteServer(it) },
            onDismiss = { showRemoteServers = false }
        )
    }

    if (showSettings) {
        val updateSummary = when (val st = uiState.updateState) {
            is UpdateUiState.Available -> "Update v${st.info.version} available"
            is UpdateUiState.ReadyToInstall -> "v${st.info.version} downloaded & verified"
            is UpdateUiState.LatestInstalled -> "Up to date (v${BuildConfig.VERSION_NAME})"
            is UpdateUiState.Error -> st.message
            else -> null
        }
        SettingsSheet(
            settings = uiState.engineSettings,
            bannedPeersCount = uiState.bannedPeersCount,
            autoCheckUpdates = uiState.autoCheckUpdates,
            betaUpdateChannel = uiState.betaUpdateChannel,
            updateStatusSummary = updateSummary,
            isCheckingUpdates = uiState.updateState is UpdateUiState.Checking,
            onUpdateSettings = { viewModel.updateEngineSettings(it) },
            onToggleAutoCheckUpdates = { viewModel.setAutoCheckUpdates(it) },
            onToggleBetaUpdateChannel = { viewModel.setBetaUpdateChannel(it) },
            onCheckForUpdates = {
                showSettings = false
                viewModel.checkForUpdates(userInitiated = true)
            },
            onOpenSupport = { showSupport = true },
            onDismiss = { showSettings = false }
        )
    }

    if (showSupport) {
        SupportSheet(onDismiss = { showSupport = false })
    }

    if (uiState.showUpdateDialog) {
        UpdateDialog(
            updateState = uiState.updateState,
            onDownload = { viewModel.downloadAvailableUpdate() },
            onInstall = { viewModel.installDownloadedUpdate() },
            onSkipVersion = { viewModel.skipAvailableUpdate(it) },
            onOpenGitHub = { url ->
                runCatching { context.startActivity(Intent(Intent.ACTION_VIEW, Uri.parse(url))) }
            },
            onDismiss = { viewModel.dismissUpdateDialog() }
        )
    }
}
