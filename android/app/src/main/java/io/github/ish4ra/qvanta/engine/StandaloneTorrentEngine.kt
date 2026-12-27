package io.github.ish4ra.qvanta.engine

import android.content.Context
import android.os.Environment
import io.github.ish4ra.qvanta.model.EngineSettings
import io.github.ish4ra.qvanta.model.TorrentFileEntry
import io.github.ish4ra.qvanta.model.TorrentItem
import io.github.ish4ra.qvanta.model.TorrentPeerEntry
import io.github.ish4ra.qvanta.model.TorrentState
import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.StateFlow
import kotlinx.coroutines.flow.asStateFlow
import org.libtorrent4j.Address
import org.libtorrent4j.Priority
import org.libtorrent4j.SessionHandle
import org.libtorrent4j.SessionManager
import org.libtorrent4j.SessionParams
import org.libtorrent4j.SettingsPack
import org.libtorrent4j.Sha1Hash
import org.libtorrent4j.TorrentFlags
import org.libtorrent4j.TorrentHandle
import org.libtorrent4j.TorrentInfo
import org.libtorrent4j.TorrentStatus
import org.libtorrent4j.swig.ip_filter
import org.libtorrent4j.swig.settings_pack
import java.io.File
import java.util.concurrent.ConcurrentHashMap
import java.util.concurrent.atomic.AtomicBoolean

/**
 * Full standalone libtorrent 2.x engine powered by libtorrent4j 2.1.0-39.
 *
 * Key engineering safeguards:
 * - Defaults to `SessionParams.setPosixDiskIO()` on Android 15+ to prevent
 *   MediaProvider FUSE `mmap` SIGABRT crashes (libtorrent4j Issue #317).
 * - Live Enhanced Edition leecher auto-ban pipeline using native libtorrent `ip_filter`.
 * - Persistent `.torrent` state directory so downloads survive app restarts.
 */
class StandaloneTorrentEngine(private val context: Context) {

    private val sessionManager = SessionManager(false)
    private val started = AtomicBoolean(false)
    private val bannedIps = ConcurrentHashMap.newKeySet<String>()

    private val _isRunning = MutableStateFlow(false)
    val isRunning: StateFlow<Boolean> = _isRunning.asStateFlow()

    private val _engineError = MutableStateFlow<String?>(null)
    val engineError: StateFlow<String?> = _engineError.asStateFlow()

    private val _bannedPeerCount = MutableStateFlow(0)
    val bannedPeerCount: StateFlow<Int> = _bannedPeerCount.asStateFlow()

    private var currentSettings: EngineSettings = EngineSettings()
    private var pausedBySafetyGuard: Boolean = false

    val defaultSaveDir: File
        get() {
            val externalDir = context.getExternalFilesDir(Environment.DIRECTORY_DOWNLOADS)
            val target = File(externalDir ?: context.filesDir, "qVanta")
            if (!target.exists()) target.mkdirs()
            return target
        }

    private val stateDir: File
        get() {
            val dir = File(context.filesDir, "qvanta_torrents")
            if (!dir.exists()) dir.mkdirs()
            return dir
        }

    @Synchronized
    fun start(settings: EngineSettings) {
        currentSettings = settings
        if (started.get() && sessionManager.isRunning) {
            applySettings(settings)
            return
        }
        runCatching {
            val sp = buildSettingsPack(settings)
            val params = SessionParams(sp)
            if (settings.posixDiskIoForAndroid15) {
                params.setPosixDiskIO()
            } else {
                params.setDefaultDiskIO()
            }
            sessionManager.start(params)
            started.set(true)
            _isRunning.value = true
            _engineError.value = null
            restorePersistedTorrents()
        }.onFailure { err ->
            _engineError.value = "Engine failed to start: ${err.message ?: err.javaClass.simpleName}"
            _isRunning.value = false
        }
    }

    @Synchronized
    fun applySettings(settings: EngineSettings) {
        currentSettings = settings
        if (!sessionManager.isRunning) return
        runCatching {
            sessionManager.applySettings(buildSettingsPack(settings))
        }
    }

    @Synchronized
    fun setSafetyGuardPaused(shouldPause: Boolean) {
        if (!sessionManager.isRunning) return
        if (shouldPause && !pausedBySafetyGuard) {
            pausedBySafetyGuard = true
            sessionManager.pause()
        } else if (!shouldPause && pausedBySafetyGuard) {
            pausedBySafetyGuard = false
            sessionManager.resume()
        }
    }

    @Synchronized
    fun stop() {
        if (sessionManager.isRunning) {
            runCatching { sessionManager.stop() }
        }
        started.set(false)
        _isRunning.value = false
    }

    fun addMagnet(magnetUri: String, saveDir: File = defaultSaveDir): Result<Unit> = runCatching {
        ensureStarted()
        val trimmed = magnetUri.trim()
        require(trimmed.startsWith("magnet:?", ignoreCase = true)) {
            "Magnet URI must start with magnet:?"
        }
        if (!saveDir.exists()) saveDir.mkdirs()
        sessionManager.download(trimmed, saveDir, TorrentFlags.AUTO_MANAGED)
        persistMagnet(trimmed)
    }

    fun addTorrentBytes(bytes: ByteArray, saveDir: File = defaultSaveDir): Result<Unit> = runCatching {
        ensureStarted()
        val info = TorrentInfo(bytes)
        require(info.isValid) { "Invalid .torrent file" }
        if (!saveDir.exists()) saveDir.mkdirs()
        sessionManager.download(info, saveDir)
        val hashHex = info.infoHash().toHex()
        File(stateDir, "$hashHex.torrent").writeBytes(bytes)
    }

    fun pauseTorrent(infoHashHex: String) {
        findHandle(infoHashHex)?.let { handle ->
            handle.unsetFlags(TorrentFlags.AUTO_MANAGED)
            handle.pause()
        }
    }

    fun resumeTorrent(infoHashHex: String) {
        findHandle(infoHashHex)?.let { handle ->
            handle.setFlags(TorrentFlags.AUTO_MANAGED)
            handle.resume()
        }
    }

    fun pauseAll() {
        if (sessionManager.isRunning) sessionManager.pause()
    }

    fun resumeAll() {
        if (sessionManager.isRunning) {
            pausedBySafetyGuard = false
            sessionManager.resume()
        }
    }

    fun forceRecheck(infoHashHex: String) {
        findHandle(infoHashHex)?.forceRecheck()
    }

    fun forceReannounce(infoHashHex: String) {
        findHandle(infoHashHex)?.forceReannounce()
    }

    fun toggleSequentialDownload(infoHashHex: String) {
        findHandle(infoHashHex)?.let { handle ->
            val current = (handle.flags.to_int() and TorrentFlags.SEQUENTIAL_DOWNLOAD.to_int()) != 0
            if (current) {
                handle.unsetFlags(TorrentFlags.SEQUENTIAL_DOWNLOAD)
            } else {
                handle.setFlags(TorrentFlags.SEQUENTIAL_DOWNLOAD)
            }
        }
    }

    fun enableSequentialForStreaming(infoHashHex: String, fileIndex: Int) {
        findHandle(infoHashHex)?.let { handle ->
            handle.setFlags(TorrentFlags.SEQUENTIAL_DOWNLOAD)
            val info = handle.torrentFile() ?: return
            if (fileIndex in 0 until info.numFiles()) {
                handle.filePriority(fileIndex, Priority.TOP_PRIORITY)
                // Boost first and last pieces of the target media file for instant player seeking
                val firstPiece = info.mapFile(fileIndex, 0L, 1).piece()
                val fileSize = info.files().fileSize(fileIndex)
                val lastPiece = info.mapFile(fileIndex, (fileSize - 1L).coerceAtLeast(0L), 1).piece()
                if (firstPiece in 0 until info.numPieces()) {
                    handle.piecePriority(firstPiece, Priority.TOP_PRIORITY)
                }
                if (lastPiece in 0 until info.numPieces()) {
                    handle.piecePriority(lastPiece, Priority.TOP_PRIORITY)
                }
            }
        }
    }

    fun removeTorrent(infoHashHex: String, deleteFiles: Boolean) {
        findHandle(infoHashHex)?.let { handle ->
            if (deleteFiles) {
                sessionManager.remove(handle, SessionHandle.DELETE_FILES)
            } else {
                sessionManager.remove(handle)
            }
            File(stateDir, "$infoHashHex.torrent").delete()
        }
    }

    fun setFilePriority(infoHashHex: String, fileIndex: Int, enabled: Boolean) {
        findHandle(infoHashHex)?.filePriority(
            fileIndex,
            if (enabled) Priority.DEFAULT else Priority.IGNORE
        )
    }

    fun snapshotTorrents(): List<TorrentItem> {
        if (!sessionManager.isRunning) return emptyList()
        val handles = runCatching {
            SessionHandle(sessionManager.swig()).torrents()
        }.getOrDefault(emptyList())

        var newlyBanned = false
        val items = handles.mapNotNull { handle ->
            if (!handle.isValid) return@mapNotNull null
            val st = handle.status()
            val hashHex = handle.infoHash().toHex()
            val pausedFlag = (st.flags().to_int() and TorrentFlags.PAUSED.to_int()) != 0
            val sequentialFlag = (st.flags().to_int() and TorrentFlags.SEQUENTIAL_DOWNLOAD.to_int()) != 0
            val state = mapState(st, pausedFlag)

            val totalBytes = st.totalWanted().takeIf { it > 0L } ?: st.total()
            val doneBytes = st.totalWantedDone().takeIf { it > 0L } ?: st.totalDone()
            val dlRate = st.downloadPayloadRate().toLong().coerceAtLeast(0L)
            val ulRate = st.uploadPayloadRate().toLong().coerceAtLeast(0L)
            val remaining = (totalBytes - doneBytes).coerceAtLeast(0L)
            val eta = when {
                remaining == 0L -> 0L
                dlRate <= 0L -> -1L
                else -> remaining / dlRate
            }
            val ratio = if (st.allTimeDownload() > 0L) {
                st.allTimeUpload().toDouble() / st.allTimeDownload().toDouble()
            } else {
                0.0
            }

            // Sample up to 96 evenly distributed pieces for crisp rounded-pill PiecesBar
            val piecesBitfield = st.pieces()
            val numPieces = st.numPieces().coerceAtLeast(0)
            val piecesSample = if (numPieces > 0) {
                val buckets = minOf(numPieces, 96)
                List(buckets) { idx ->
                    val pieceIdx = ((idx.toLong() * numPieces) / buckets).toInt().coerceIn(0, numPieces - 1)
                    piecesBitfield.getBit(pieceIdx)
                }
            } else {
                emptyList()
            }

            // Files snapshot
            val saveRoot = handle.savePath()
            val info = handle.torrentFile()
            val files = if (info != null && info.isValid) {
                val storage = info.files()
                val progressArr = runCatching { handle.fileProgress() }.getOrNull()
                val priorities = runCatching { handle.filePriorities() }.getOrNull()
                List(storage.numFiles()) { i ->
                    val relPath = storage.filePath(i)
                    TorrentFileEntry(
                        index = i,
                        name = storage.fileName(i),
                        relativePath = relPath,
                        sizeBytes = storage.fileSize(i),
                        downloadedBytes = progressArr?.getOrNull(i) ?: 0L,
                        priority = priorities?.getOrNull(i)?.swig()?.toInt() ?: Priority.DEFAULT.swig().toInt(),
                        absolutePath = File(saveRoot, relPath).absolutePath
                    )
                }
            } else {
                emptyList()
            }

            // Peers + live Enhanced Edition leecher auto-ban evaluation
            val rawPeers = runCatching { handle.peerInfo() }.getOrDefault(emptyList())
            val peers = rawPeers.map { p ->
                val eval = EnhancedPeerFilter.evaluateClient(p.client())
                if (eval.shouldBan && currentSettings.enhancedPeerAutoBan) {
                    val ip = EnhancedPeerFilter.extractBareIp(p.ip())
                    if (ip != null && bannedIps.add(ip)) {
                        newlyBanned = true
                    }
                }
                TorrentPeerEntry(
                    ip = p.ip(),
                    client = p.client().ifBlank { "Unknown" },
                    downSpeedBytes = p.downSpeed().toLong().coerceAtLeast(0L),
                    upSpeedBytes = p.upSpeed().toLong().coerceAtLeast(0L),
                    progress = p.progress(),
                    flaggedByEnhancedFilter = eval.shouldBan
                )
            }

            val trackers = runCatching {
                handle.trackers().map { entry: org.libtorrent4j.AnnounceEntry -> entry.url() }
            }.getOrDefault(emptyList())
            val errCode = st.errorCode()
            val errMsg = if (errCode != null && errCode.isError) errCode.message else null

            TorrentItem(
                id = hashHex,
                name = st.name().ifBlank { hashHex.take(12) },
                state = state,
                progress = st.progress().coerceIn(0f, 1f),
                totalSizeBytes = totalBytes,
                downloadedBytes = doneBytes,
                uploadedBytes = st.allTimeUpload(),
                downloadSpeedBytes = dlRate,
                uploadSpeedBytes = ulRate,
                etaSeconds = eta,
                ratio = ratio,
                seeds = st.numSeeds(),
                peers = st.numPeers(),
                savePath = saveRoot,
                sequentialDownload = sequentialFlag,
                addedEpochSeconds = st.addedTime(),
                piecesCompletedBitmask = piecesSample,
                trackers = trackers,
                files = files,
                connectedPeers = peers,
                errorMessage = errMsg
            )
        }

        if (newlyBanned) {
            applyBannedIpFilter()
        }
        return items.sortedByDescending { it.addedEpochSeconds }
    }

    fun sessionDownloadRate(): Long = if (sessionManager.isRunning) sessionManager.downloadRate() else 0L
    fun sessionUploadRate(): Long = if (sessionManager.isRunning) sessionManager.uploadRate() else 0L
    fun dhtNodeCount(): Long = if (sessionManager.isRunning) sessionManager.dhtNodes() else 0L

    private fun applyBannedIpFilter() {
        runCatching {
            val filter = ip_filter()
            for (ip in bannedIps) {
                val addr = runCatching { Address.parseIp(ip) }.getOrNull() ?: continue
                filter.add_rule(addr.swig(), addr.swig(), 1L)
            }
            sessionManager.swig().set_ip_filter(filter)
            _bannedPeerCount.value = bannedIps.size
        }
    }

    private fun findHandle(infoHashHex: String): TorrentHandle? {
        if (!sessionManager.isRunning) return null
        return runCatching { sessionManager.find(Sha1Hash.parseHex(infoHashHex)) }
            .getOrNull()
            ?.takeIf { it.isValid }
    }

    private fun ensureStarted() {
        if (!sessionManager.isRunning) {
            start(currentSettings)
        }
    }

    private fun persistMagnet(magnetUri: String) {
        val file = File(stateDir, "magnets.txt")
        val existing = if (file.exists()) file.readLines().toMutableSet() else mutableSetOf()
        if (existing.add(magnetUri)) {
            file.writeText(existing.joinToString("\n"))
        }
    }

    private fun restorePersistedTorrents() {
        stateDir.listFiles { f -> f.extension.equals("torrent", ignoreCase = true) }?.forEach { file ->
            runCatching {
                val info = TorrentInfo(file)
                if (info.isValid) sessionManager.download(info, defaultSaveDir)
            }
        }
        val magnetsFile = File(stateDir, "magnets.txt")
        if (magnetsFile.exists()) {
            magnetsFile.readLines().filter { it.startsWith("magnet:?") }.forEach { uri ->
                runCatching { sessionManager.download(uri, defaultSaveDir, TorrentFlags.AUTO_MANAGED) }
            }
        }
    }

    private fun buildSettingsPack(settings: EngineSettings): SettingsPack {
        val sp = SettingsPack()
        sp.setString(settings_pack.string_types.user_agent.swigValue(), "qVanta/0.2.0")
        sp.setBoolean(settings_pack.bool_types.enable_dht.swigValue(), settings.enableDht)
        sp.setBoolean(settings_pack.bool_types.enable_lsd.swigValue(), settings.enableLsd)
        sp.setBoolean(settings_pack.bool_types.enable_upnp.swigValue(), true)
        sp.setBoolean(settings_pack.bool_types.enable_natpmp.swigValue(), true)
        sp.downloadRateLimit(settings.downloadLimitKiB * 1024)
        sp.uploadRateLimit(settings.uploadLimitKiB * 1024)
        sp.activeDownloads(settings.maxActiveDownloads)
        sp.activeSeeds(settings.maxActiveSeeds)
        sp.activeLimit(settings.maxActiveDownloads + settings.maxActiveSeeds)
        return sp
    }

    private fun mapState(st: TorrentStatus, isPaused: Boolean): TorrentState {
        if (st.errorCode().isError) return TorrentState.ERROR
        if (isPaused) return if (st.isFinished) TorrentState.COMPLETED else TorrentState.PAUSED
        return when (st.state()) {
            TorrentStatus.State.CHECKING_FILES,
            TorrentStatus.State.CHECKING_RESUME_DATA -> TorrentState.CHECKING
            TorrentStatus.State.DOWNLOADING_METADATA -> TorrentState.METADATA
            TorrentStatus.State.DOWNLOADING -> if (st.downloadPayloadRate() > 0) TorrentState.DOWNLOADING else TorrentState.STALLED
            TorrentStatus.State.FINISHED -> TorrentState.COMPLETED
            TorrentStatus.State.SEEDING -> TorrentState.SEEDING
            else -> TorrentState.QUEUED
        }
    }
}
