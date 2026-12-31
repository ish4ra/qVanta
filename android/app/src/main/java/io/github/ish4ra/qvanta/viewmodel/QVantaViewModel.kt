package io.github.ish4ra.qvanta.viewmodel

import android.app.Application
import android.content.Intent
import android.net.Uri
import androidx.lifecycle.AndroidViewModel
import androidx.lifecycle.viewModelScope
import io.github.ish4ra.qvanta.BuildConfig
import io.github.ish4ra.qvanta.QVantaApplication
import io.github.ish4ra.qvanta.engine.DeviceEnvironmentSnapshot
import io.github.ish4ra.qvanta.engine.QVantaTorrentService
import io.github.ish4ra.qvanta.engine.SafetyGuardDecision
import io.github.ish4ra.qvanta.engine.SafetyGuardEvaluator
import io.github.ish4ra.qvanta.model.ActiveWorkspace
import io.github.ish4ra.qvanta.model.EngineSettings
import io.github.ish4ra.qvanta.model.RemoteServerProfile
import io.github.ish4ra.qvanta.model.SpeedSample
import io.github.ish4ra.qvanta.model.TorrentFileEntry
import io.github.ish4ra.qvanta.model.TorrentFilter
import io.github.ish4ra.qvanta.model.TorrentItem
import io.github.ish4ra.qvanta.model.TorrentState
import io.github.ish4ra.qvanta.remote.QBitWebUiClient
import io.github.ish4ra.qvanta.theme.ProgressBarStyle
import io.github.ish4ra.qvanta.theme.QVantaThemeConfig
import io.github.ish4ra.qvanta.theme.QVantaThemeProfileJson
import io.github.ish4ra.qvanta.theme.ThemeMode
import io.github.ish4ra.qvanta.update.InstallLaunchResult
import io.github.ish4ra.qvanta.update.QVantaUpdateChecker
import io.github.ish4ra.qvanta.update.UpdateUiState
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.delay
import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.StateFlow
import kotlinx.coroutines.flow.asStateFlow
import kotlinx.coroutines.flow.update
import kotlinx.coroutines.isActive
import kotlinx.coroutines.launch
import kotlinx.coroutines.withContext
import java.io.File
import java.util.UUID

data class QVantaUiState(
    val workspace: ActiveWorkspace = ActiveWorkspace.Standalone,
    val remoteServers: List<RemoteServerProfile> = emptyList(),
    val torrents: List<TorrentItem> = emptyList(),
    val filter: TorrentFilter = TorrentFilter.ALL,
    val searchQuery: String = "",
    val downloadSpeedBytes: Long = 0L,
    val uploadSpeedBytes: Long = 0L,
    val speedHistory: List<SpeedSample> = emptyList(),
    val dhtNodes: Long = 0L,
    val bannedPeersCount: Int = 0,
    val remoteServerVersion: String? = null,
    val statusBanner: String? = null,
    val safetyDecision: SafetyGuardDecision = SafetyGuardDecision(true, null),
    val deviceEnv: DeviceEnvironmentSnapshot = DeviceEnvironmentSnapshot(),
    val themeConfig: QVantaThemeConfig = QVantaThemeConfig(),
    val engineSettings: EngineSettings = EngineSettings(),
    val autoCheckUpdates: Boolean = true,
    val betaUpdateChannel: Boolean = false,
    val updateState: UpdateUiState = UpdateUiState.Idle,
    val showUpdateDialog: Boolean = false,
    val snackbarMessage: String? = null
) {
    val visibleTorrents: List<TorrentItem>
        get() {
            val q = searchQuery.trim().lowercase()
            return torrents.filter { item ->
                val matchesFilter = when (filter) {
                    TorrentFilter.ALL -> true
                    TorrentFilter.DOWNLOADING -> item.state == TorrentState.DOWNLOADING ||
                        item.state == TorrentState.STALLED ||
                        item.state == TorrentState.METADATA ||
                        item.state == TorrentState.CHECKING
                    TorrentFilter.SEEDING -> item.state == TorrentState.SEEDING
                    TorrentFilter.PAUSED -> item.state == TorrentState.PAUSED
                    TorrentFilter.COMPLETED -> item.state == TorrentState.COMPLETED || item.progress >= 0.999f
                }
                val matchesQuery = q.isEmpty() || item.name.lowercase().contains(q)
                matchesFilter && matchesQuery
            }
        }
}

class QVantaViewModel(application: Application) : AndroidViewModel(application) {
    private val app = application as QVantaApplication
    private val prefs = app.preferences
    private val engine = app.standaloneEngine
    private val safetyGuard = app.safetyGuard
    private val updateChecker = QVantaUpdateChecker()

    private val _uiState = MutableStateFlow(
        QVantaUiState(
            remoteServers = prefs.loadRemoteServers(),
            themeConfig = prefs.loadThemeConfig(),
            engineSettings = prefs.loadEngineSettings(),
            autoCheckUpdates = prefs.isAutoCheckUpdatesEnabled(),
            betaUpdateChannel = prefs.isBetaUpdateChannelEnabled()
        )
    )
    val uiState: StateFlow<QVantaUiState> = _uiState.asStateFlow()

    private var activeRemoteClient: QBitWebUiClient? = null

    init {
        safetyGuard.startMonitoring()
        viewModelScope.launch(Dispatchers.IO) {
            engine.start(_uiState.value.engineSettings)
            QVantaTorrentService.start(app)
        }

        // Silent startup update check (throttled to every 12h) for direct/GitHub builds
        if (BuildConfig.ENABLE_IN_APP_UPDATER && _uiState.value.autoCheckUpdates) {
            val now = System.currentTimeMillis()
            val lastCheck = prefs.getLastUpdateCheckEpochMs()
            if (now - lastCheck >= 12L * 60L * 60L * 1000L) {
                checkForUpdates(userInitiated = false)
            }
        }

        // Observe device network/battery changes for VPN Kill-Switch & safety guards
        viewModelScope.launch {
            safetyGuard.environment.collect { env ->
                val decision = SafetyGuardEvaluator.evaluate(_uiState.value.engineSettings.safetyPolicy, env)
                _uiState.update { it.copy(deviceEnv = env, safetyDecision = decision) }
                if (_uiState.value.workspace.isStandalone) {
                    withContext(Dispatchers.IO) {
                        engine.setSafetyGuardPaused(!decision.allowTransfers)
                    }
                }
            }
        }

        // Live 1.5s telemetry & torrent polling loop for active workspace
        viewModelScope.launch {
            while (isActive) {
                pollWorkspaceOnce()
                delay(1_500L)
            }
        }
    }

    override fun onCleared() {
        safetyGuard.stopMonitoring()
        app.streamServer.stop()
        super.onCleared()
    }

    private suspend fun pollWorkspaceOnce() {
        when (val ws = _uiState.value.workspace) {
            is ActiveWorkspace.Standalone -> {
                val snapshot = withContext(Dispatchers.IO) { engine.snapshotTorrents() }
                val dl = engine.sessionDownloadRate()
                val ul = engine.sessionUploadRate()
                val dht = engine.dhtNodeCount()
                val banned = engine.bannedPeerCount.value
                val err = engine.engineError.value
                _uiState.update { cur ->
                    val nextHistory = (cur.speedHistory + SpeedSample(System.currentTimeMillis(), dl, ul))
                        .takeLast(60)
                    cur.copy(
                        torrents = snapshot,
                        downloadSpeedBytes = dl,
                        uploadSpeedBytes = ul,
                        speedHistory = nextHistory,
                        dhtNodes = dht,
                        bannedPeersCount = banned,
                        statusBanner = err ?: cur.safetyDecision.blockReason
                    )
                }
            }
            is ActiveWorkspace.Remote -> {
                val client = activeRemoteClient ?: QBitWebUiClient(ws.profile).also { activeRemoteClient = it }
                val res = client.fetchSnapshot()
                res.onSuccess { snap ->
                    _uiState.update { cur ->
                        val nextHistory = (cur.speedHistory + SpeedSample(
                            System.currentTimeMillis(),
                            snap.downloadSpeedBytes,
                            snap.uploadSpeedBytes
                        )).takeLast(60)
                        cur.copy(
                            torrents = snap.torrents,
                            downloadSpeedBytes = snap.downloadSpeedBytes,
                            uploadSpeedBytes = snap.uploadSpeedBytes,
                            speedHistory = nextHistory,
                            remoteServerVersion = snap.serverVersion,
                            statusBanner = null
                        )
                    }
                }.onFailure { err ->
                    _uiState.update {
                        it.copy(statusBanner = "Remote unreachable: ${err.message ?: "connection error"}")
                    }
                }
            }
        }
    }

    fun selectWorkspace(workspace: ActiveWorkspace) {
        activeRemoteClient = when (workspace) {
            is ActiveWorkspace.Standalone -> null
            is ActiveWorkspace.Remote -> QBitWebUiClient(workspace.profile)
        }
        _uiState.update {
            it.copy(
                workspace = workspace,
                torrents = emptyList(),
                speedHistory = emptyList(),
                downloadSpeedBytes = 0L,
                uploadSpeedBytes = 0L,
                statusBanner = null
            )
        }
        viewModelScope.launch {
            if (workspace is ActiveWorkspace.Remote) {
                activeRemoteClient?.login()?.onFailure { err ->
                    showMessage("Login failed: ${err.message}")
                }
            }
            pollWorkspaceOnce()
        }
    }

    fun setFilter(filter: TorrentFilter) {
        _uiState.update { it.copy(filter = filter) }
    }

    fun setSearchQuery(query: String) {
        _uiState.update { it.copy(searchQuery = query) }
    }

    fun clearSearchAndFilters() {
        _uiState.update { it.copy(filter = TorrentFilter.ALL, searchQuery = "") }
    }

    fun addMagnet(magnetUri: String) {
        viewModelScope.launch {
            val trimmed = magnetUri.trim()
            if (!trimmed.startsWith("magnet:?", ignoreCase = true)) {
                showMessage("Invalid magnet link — must start with magnet:?")
                return@launch
            }
            val result = when (_uiState.value.workspace) {
                is ActiveWorkspace.Standalone -> withContext(Dispatchers.IO) { engine.addMagnet(trimmed) }
                is ActiveWorkspace.Remote -> activeRemoteClient?.addMagnet(trimmed)
                    ?: Result.failure(IllegalStateException("No remote server connected"))
            }
            result.onSuccess {
                showMessage("Magnet added to ${_uiState.value.workspace.title}")
                pollWorkspaceOnce()
            }.onFailure { err ->
                showMessage("Failed to add magnet: ${err.message}")
            }
        }
    }

    fun addTorrentFromUri(uri: Uri) {
        viewModelScope.launch {
            val bytesResult = withContext(Dispatchers.IO) {
                runCatching {
                    app.contentResolver.openInputStream(uri)?.use { it.readBytes() }
                        ?: error("Could not read .torrent file")
                }
            }
            val bytes = bytesResult.getOrElse {
                showMessage("Failed to read file: ${it.message}")
                return@launch
            }
            val fileName = uri.lastPathSegment?.substringAfterLast('/') ?: "torrent.torrent"
            val result = when (_uiState.value.workspace) {
                is ActiveWorkspace.Standalone -> withContext(Dispatchers.IO) { engine.addTorrentBytes(bytes) }
                is ActiveWorkspace.Remote -> activeRemoteClient?.addTorrentBytes(fileName, bytes)
                    ?: Result.failure(IllegalStateException("No remote server connected"))
            }
            result.onSuccess {
                showMessage("Torrent added to ${_uiState.value.workspace.title}")
                pollWorkspaceOnce()
            }.onFailure { err ->
                showMessage("Failed to add torrent: ${err.message}")
            }
        }
    }

    fun pauseTorrent(id: String) {
        viewModelScope.launch {
            when (_uiState.value.workspace) {
                is ActiveWorkspace.Standalone -> withContext(Dispatchers.IO) { engine.pauseTorrent(id) }
                is ActiveWorkspace.Remote -> activeRemoteClient?.pause(id)
            }
            pollWorkspaceOnce()
        }
    }

    fun resumeTorrent(id: String) {
        viewModelScope.launch {
            when (_uiState.value.workspace) {
                is ActiveWorkspace.Standalone -> withContext(Dispatchers.IO) { engine.resumeTorrent(id) }
                is ActiveWorkspace.Remote -> activeRemoteClient?.resume(id)
            }
            pollWorkspaceOnce()
        }
    }

    fun pauseAll() {
        viewModelScope.launch {
            when (_uiState.value.workspace) {
                is ActiveWorkspace.Standalone -> withContext(Dispatchers.IO) { engine.pauseAll() }
                is ActiveWorkspace.Remote -> activeRemoteClient?.pause("all")
            }
            showMessage("Paused all transfers")
            pollWorkspaceOnce()
        }
    }

    fun resumeAll() {
        viewModelScope.launch {
            when (_uiState.value.workspace) {
                is ActiveWorkspace.Standalone -> withContext(Dispatchers.IO) { engine.resumeAll() }
                is ActiveWorkspace.Remote -> activeRemoteClient?.resume("all")
            }
            showMessage("Resumed all transfers")
            pollWorkspaceOnce()
        }
    }

    fun recheckTorrent(id: String) {
        viewModelScope.launch {
            when (_uiState.value.workspace) {
                is ActiveWorkspace.Standalone -> withContext(Dispatchers.IO) { engine.forceRecheck(id) }
                is ActiveWorkspace.Remote -> activeRemoteClient?.recheck(id)
            }
            showMessage("Recheck started")
        }
    }

    fun toggleSequential(id: String) {
        viewModelScope.launch {
            when (_uiState.value.workspace) {
                is ActiveWorkspace.Standalone -> withContext(Dispatchers.IO) { engine.toggleSequentialDownload(id) }
                is ActiveWorkspace.Remote -> activeRemoteClient?.toggleSequential(id)
            }
            showMessage("Toggled sequential download")
            pollWorkspaceOnce()
        }
    }

    fun removeTorrent(id: String, deleteFiles: Boolean) {
        viewModelScope.launch {
            when (_uiState.value.workspace) {
                is ActiveWorkspace.Standalone -> withContext(Dispatchers.IO) { engine.removeTorrent(id, deleteFiles) }
                is ActiveWorkspace.Remote -> activeRemoteClient?.delete(id, deleteFiles)
            }
            showMessage(if (deleteFiles) "Removed torrent and deleted files" else "Removed torrent")
            pollWorkspaceOnce()
        }
    }

    fun setFileEnabled(torrentId: String, fileIndex: Int, enabled: Boolean) {
        if (!_uiState.value.workspace.isStandalone) return
        viewModelScope.launch(Dispatchers.IO) {
            engine.setFilePriority(torrentId, fileIndex, enabled)
        }
    }

    fun streamFileExternally(torrentId: String, entry: TorrentFileEntry): Intent? {
        val absPath = entry.absolutePath ?: return null
        val file = File(absPath)
        if (!file.exists()) {
            showMessage("File not allocated on disk yet — wait a few seconds")
            return null
        }
        viewModelScope.launch(Dispatchers.IO) {
            engine.enableSequentialForStreaming(torrentId, entry.index)
        }
        val url = app.streamServer.registerFile(file)
        val mime = if (entry.name.lowercase().endsWith(".mp3") || entry.name.lowercase().endsWith(".flac")) {
            "audio/*"
        } else {
            "video/*"
        }
        return Intent(Intent.ACTION_VIEW).apply {
            setDataAndType(Uri.parse(url), mime)
            addFlags(Intent.FLAG_ACTIVITY_NEW_TASK)
        }
    }

    // Theme Engine Operations
    fun selectFixedPreset(presetId: String) {
        updateThemeConfig(_uiState.value.themeConfig.copy(mode = ThemeMode.FIXED_PRESET, fixedPresetId = presetId))
    }

    fun enableAutoSystemTheme() {
        updateThemeConfig(_uiState.value.themeConfig.copy(mode = ThemeMode.AUTO_SYSTEM))
    }

    fun setProgressBarStyle(style: ProgressBarStyle) {
        updateThemeConfig(_uiState.value.themeConfig.copy(progressBarStyle = style))
    }

    fun setCustomAccentHex(hex: String?) {
        updateThemeConfig(_uiState.value.themeConfig.copy(customAccentHex = hex))
    }

    fun exportThemeJson(): String = QVantaThemeProfileJson.export(_uiState.value.themeConfig)

    fun importThemeJson(rawJson: String): Boolean {
        val parsed = QVantaThemeProfileJson.parse(rawJson)
        return parsed.fold(
            onSuccess = { cfg ->
                updateThemeConfig(cfg)
                showMessage("Imported Desktop-compatible theme profile")
                true
            },
            onFailure = { err ->
                showMessage("Invalid theme JSON: ${err.message}")
                false
            }
        )
    }

    private fun updateThemeConfig(config: QVantaThemeConfig) {
        prefs.saveThemeConfig(config)
        _uiState.update { it.copy(themeConfig = config) }
    }

    // Engine & Safety Settings
    fun updateEngineSettings(settings: EngineSettings) {
        prefs.saveEngineSettings(settings)
        val decision = SafetyGuardEvaluator.evaluate(settings.safetyPolicy, _uiState.value.deviceEnv)
        _uiState.update { it.copy(engineSettings = settings, safetyDecision = decision) }
        viewModelScope.launch(Dispatchers.IO) {
            engine.applySettings(settings)
            engine.setSafetyGuardPaused(!decision.allowTransfers)
        }
    }

    // Remote Servers CRUD
    fun addOrUpdateRemoteServer(
        name: String,
        baseUrl: String,
        username: String,
        password: String,
        trustSelfSigned: Boolean,
        existingId: String? = null
    ) {
        val cleanUrl = baseUrl.trim().trimEnd('/')
        if (!cleanUrl.startsWith("http://") && !cleanUrl.startsWith("https://")) {
            showMessage("Server URL must start with http:// or https://")
            return
        }
        val profile = RemoteServerProfile(
            id = existingId ?: UUID.randomUUID().toString(),
            name = name.trim().ifBlank { cleanUrl.removePrefix("https://").removePrefix("http://") },
            baseUrl = cleanUrl,
            username = username.trim(),
            password = password,
            trustSelfSignedCerts = trustSelfSigned
        )
        val updated = _uiState.value.remoteServers.filterNot { it.id == profile.id } + profile
        prefs.saveRemoteServers(updated)
        _uiState.update { it.copy(remoteServers = updated) }
        showMessage("Saved server ${profile.name}")
    }

    fun deleteRemoteServer(id: String) {
        val updated = _uiState.value.remoteServers.filterNot { it.id == id }
        prefs.saveRemoteServers(updated)
        val currentWs = _uiState.value.workspace
        _uiState.update { it.copy(remoteServers = updated) }
        if (currentWs is ActiveWorkspace.Remote && currentWs.profile.id == id) {
            selectWorkspace(ActiveWorkspace.Standalone)
        }
    }

    fun testRemoteServer(profile: RemoteServerProfile, onResult: (Result<String>) -> Unit) {
        viewModelScope.launch {
            val res = QBitWebUiClient(profile).login()
            onResult(res)
        }
    }

    fun setAutoCheckUpdates(enabled: Boolean) {
        prefs.setAutoCheckUpdatesEnabled(enabled)
        _uiState.update { it.copy(autoCheckUpdates = enabled) }
    }

    fun setBetaUpdateChannel(enabled: Boolean) {
        prefs.setBetaUpdateChannelEnabled(enabled)
        _uiState.update { it.copy(betaUpdateChannel = enabled) }
    }

    fun checkForUpdates(userInitiated: Boolean) {
        if (!BuildConfig.ENABLE_IN_APP_UPDATER) {
            if (userInitiated) {
                showMessage("Updates are managed by F-Droid / IzzyOnDroid on this build")
            }
            return
        }
        viewModelScope.launch {
            _uiState.update { it.copy(updateState = UpdateUiState.Checking) }
            val result = updateChecker.checkForUpdates(
                currentVersion = BuildConfig.VERSION_NAME,
                includePrereleases = _uiState.value.betaUpdateChannel
            )
            prefs.setLastUpdateCheckEpochMs(System.currentTimeMillis())

            result.onSuccess { info ->
                if (info == null) {
                    _uiState.update { it.copy(updateState = UpdateUiState.LatestInstalled) }
                    if (userInitiated) {
                        showMessage("You're up to date (qVanta v${BuildConfig.VERSION_NAME})")
                    }
                } else {
                    val skipped = prefs.getSkippedUpdateVersion()
                    if (!userInitiated && skipped == info.version) {
                        _uiState.update { it.copy(updateState = UpdateUiState.Idle) }
                    } else {
                        _uiState.update {
                            it.copy(
                                updateState = UpdateUiState.Available(info),
                                showUpdateDialog = userInitiated
                            )
                        }
                    }
                }
            }.onFailure { err ->
                _uiState.update {
                    it.copy(updateState = UpdateUiState.Error(err.message ?: "Update check failed"))
                }
                if (userInitiated) {
                    showMessage("Update check failed: ${err.message ?: "network error"}")
                }
            }
        }
    }

    fun openUpdateDialog() {
        _uiState.update { it.copy(showUpdateDialog = true) }
    }

    fun dismissUpdateDialog() {
        _uiState.update { it.copy(showUpdateDialog = false) }
    }

    fun skipAvailableUpdate(version: String) {
        prefs.setSkippedUpdateVersion(version)
        _uiState.update { it.copy(updateState = UpdateUiState.Idle, showUpdateDialog = false) }
        showMessage("Skipped update v$version")
    }

    fun downloadAvailableUpdate() {
        val info = when (val st = _uiState.value.updateState) {
            is UpdateUiState.Available -> st.info
            is UpdateUiState.Error -> st.info
            else -> null
        } ?: return

        viewModelScope.launch {
            _uiState.update {
                it.copy(
                    updateState = UpdateUiState.Downloading(
                        info = info,
                        downloadedBytes = 0L,
                        totalBytes = info.assetSizeBytes,
                        status = "Preparing download..."
                    )
                )
            }
            val res = updateChecker.downloadAndVerifyApk(app, info) { dl, total, status ->
                _uiState.update {
                    it.copy(
                        updateState = UpdateUiState.Downloading(
                            info = info,
                            downloadedBytes = dl,
                            totalBytes = total,
                            status = status
                        )
                    )
                }
            }
            res.onSuccess { (file, verified) ->
                _uiState.update {
                    it.copy(updateState = UpdateUiState.ReadyToInstall(info, file, verified))
                }
                installDownloadedUpdate()
            }.onFailure { err ->
                _uiState.update {
                    it.copy(updateState = UpdateUiState.Error(err.message ?: "Download failed", info))
                }
            }
        }
    }

    fun installDownloadedUpdate() {
        val ready = _uiState.value.updateState as? UpdateUiState.ReadyToInstall ?: return
        when (QVantaUpdateChecker.launchApkInstaller(app, ready.apkFile)) {
            InstallLaunchResult.LAUNCHED -> {
                showMessage("Installer opened for qVanta v${ready.info.version}")
            }
            InstallLaunchResult.NEEDS_UNKNOWN_SOURCES_PERMISSION -> {
                showMessage("Allow 'Install unknown apps' for qVanta, then tap Install Update again")
            }
            InstallLaunchResult.FAILED -> {
                showMessage("Could not launch Android package installer")
            }
        }
    }

    fun consumeSnackbar() {
        _uiState.update { it.copy(snackbarMessage = null) }
    }

    fun showMessage(msg: String) {
        _uiState.update { it.copy(snackbarMessage = msg) }
    }
}
