package io.github.ish4ra.qvanta.remote

import io.github.ish4ra.qvanta.model.RemoteServerProfile
import io.github.ish4ra.qvanta.model.TorrentItem
import io.github.ish4ra.qvanta.model.TorrentState
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.withContext
import kotlinx.serialization.SerialName
import kotlinx.serialization.Serializable
import kotlinx.serialization.json.Json
import okhttp3.Cookie
import okhttp3.CookieJar
import okhttp3.FormBody
import okhttp3.HttpUrl
import okhttp3.MediaType.Companion.toMediaType
import okhttp3.MultipartBody
import okhttp3.OkHttpClient
import okhttp3.Request
import okhttp3.RequestBody.Companion.toRequestBody
import java.security.SecureRandom
import java.security.cert.X509Certificate
import java.util.concurrent.ConcurrentHashMap
import java.util.concurrent.TimeUnit
import javax.net.ssl.SSLContext
import javax.net.ssl.TrustManager
import javax.net.ssl.X509TrustManager

data class RemoteSnapshot(
    val torrents: List<TorrentItem>,
    val downloadSpeedBytes: Long,
    val uploadSpeedBytes: Long,
    val serverVersion: String
)

/**
 * Full qVanta Desktop / qBittorrent WebUI API v2 client supporting both v5.x (`stop`/`start`)
 * and v4.x (`pause`/`resume`) endpoints with automatic session cookie login.
 */
class QBitWebUiClient(private val profile: RemoteServerProfile) {

    private val json = Json { ignoreUnknownKeys = true; isLenient = true }
    private val normalizedBaseUrl: String = profile.baseUrl.trim().trimEnd('/')

    private val cookieStore = ConcurrentHashMap<String, MutableList<Cookie>>()
    private val httpClient: OkHttpClient = buildHttpClient(profile.trustSelfSignedCerts)

    private var cachedVersion: String = ""

    @Serializable
    private data class RemoteTorrentDto(
        val hash: String = "",
        val name: String = "",
        val state: String = "",
        val progress: Float = 0f,
        val size: Long = 0L,
        val downloaded: Long = 0L,
        val uploaded: Long = 0L,
        val dlspeed: Long = 0L,
        val upspeed: Long = 0L,
        val eta: Long = -1L,
        val ratio: Double = 0.0,
        @SerialName("num_seeds") val numSeeds: Int = 0,
        @SerialName("num_leechs") val numPeers: Int = 0,
        @SerialName("save_path") val savePath: String = "",
        @SerialName("seq_dl") val seqDl: Boolean = false,
        @SerialName("f_l_piece_prio") val firstLastPrio: Boolean = false,
        @SerialName("added_on") val addedOn: Long = 0L
    )

    @Serializable
    private data class TransferInfoDto(
        @SerialName("dl_info_speed") val dlSpeed: Long = 0L,
        @SerialName("up_info_speed") val upSpeed: Long = 0L
    )

    suspend fun login(): Result<String> = withContext(Dispatchers.IO) {
        runCatching {
            val form = FormBody.Builder()
                .add("username", profile.username)
                .add("password", profile.password)
                .build()
            val req = Request.Builder()
                .url("$normalizedBaseUrl/api/v2/auth/login")
                .header("Referer", normalizedBaseUrl)
                .post(form)
                .build()
            httpClient.newCall(req).execute().use { resp ->
                val body = resp.body?.string().orEmpty().trim()
                if (!resp.isSuccessful || body.equals("Fails.", ignoreCase = true)) {
                    error("Authentication failed (${resp.code}): ${body.ifBlank { "check credentials" }}")
                }
            }
            cachedVersion = fetchVersionInternal()
            cachedVersion
        }
    }

    suspend fun fetchSnapshot(): Result<RemoteSnapshot> = withContext(Dispatchers.IO) {
        runCatching {
            val torrentsResp = executeAuthedGet("/api/v2/torrents/info")
            val dtos = json.decodeFromString<List<RemoteTorrentDto>>(torrentsResp)

            val transferResp = runCatching { executeAuthedGet("/api/v2/transfer/info") }.getOrNull()
            val transfer = transferResp?.let {
                runCatching { json.decodeFromString<TransferInfoDto>(it) }.getOrNull()
            }

            if (cachedVersion.isBlank()) {
                cachedVersion = runCatching { fetchVersionInternal() }.getOrDefault("WebUI v2")
            }

            val items = dtos.map { dto ->
                TorrentItem(
                    id = dto.hash,
                    name = dto.name.ifBlank { dto.hash.take(12) },
                    state = mapRemoteState(dto.state),
                    progress = dto.progress.coerceIn(0f, 1f),
                    totalSizeBytes = dto.size,
                    downloadedBytes = dto.downloaded,
                    uploadedBytes = dto.uploaded,
                    downloadSpeedBytes = dto.dlspeed,
                    uploadSpeedBytes = dto.upspeed,
                    etaSeconds = dto.eta,
                    ratio = dto.ratio,
                    seeds = dto.numSeeds,
                    peers = dto.numPeers,
                    savePath = dto.savePath,
                    sequentialDownload = dto.seqDl,
                    firstLastPiecePriority = dto.firstLastPrio,
                    addedEpochSeconds = dto.addedOn
                )
            }.sortedByDescending { it.addedEpochSeconds }

            RemoteSnapshot(
                torrents = items,
                downloadSpeedBytes = transfer?.dlSpeed ?: items.sumOf { it.downloadSpeedBytes },
                uploadSpeedBytes = transfer?.upSpeed ?: items.sumOf { it.uploadSpeedBytes },
                serverVersion = cachedVersion
            )
        }
    }

    suspend fun addMagnet(magnetUri: String): Result<Unit> = withContext(Dispatchers.IO) {
        runCatching {
            val form = FormBody.Builder().add("urls", magnetUri.trim()).build()
            postWithFallback("/api/v2/torrents/add", null, form)
        }
    }

    suspend fun addTorrentBytes(fileName: String, bytes: ByteArray): Result<Unit> = withContext(Dispatchers.IO) {
        runCatching {
            val body = MultipartBody.Builder()
                .setType(MultipartBody.FORM)
                .addFormDataPart(
                    "torrents",
                    fileName.ifBlank { "upload.torrent" },
                    bytes.toRequestBody("application/x-bittorrent".toMediaType())
                )
                .build()
            val req = Request.Builder()
                .url("$normalizedBaseUrl/api/v2/torrents/add")
                .header("Referer", normalizedBaseUrl)
                .post(body)
                .build()
            executeWithRelogin(req)
        }
    }

    suspend fun pause(hashes: String): Result<Unit> = withContext(Dispatchers.IO) {
        runCatching {
            val form = FormBody.Builder().add("hashes", hashes).build()
            postWithFallback("/api/v2/torrents/stop", "/api/v2/torrents/pause", form)
        }
    }

    suspend fun resume(hashes: String): Result<Unit> = withContext(Dispatchers.IO) {
        runCatching {
            val form = FormBody.Builder().add("hashes", hashes).build()
            postWithFallback("/api/v2/torrents/start", "/api/v2/torrents/resume", form)
        }
    }

    suspend fun recheck(hashes: String): Result<Unit> = withContext(Dispatchers.IO) {
        runCatching {
            val form = FormBody.Builder().add("hashes", hashes).build()
            postWithFallback("/api/v2/torrents/recheck", null, form)
        }
    }

    suspend fun toggleSequential(hashes: String): Result<Unit> = withContext(Dispatchers.IO) {
        runCatching {
            val form = FormBody.Builder().add("hashes", hashes).build()
            postWithFallback("/api/v2/torrents/toggleSequentialDownload", null, form)
        }
    }

    suspend fun delete(hashes: String, deleteFiles: Boolean): Result<Unit> = withContext(Dispatchers.IO) {
        runCatching {
            val form = FormBody.Builder()
                .add("hashes", hashes)
                .add("deleteFiles", deleteFiles.toString())
                .build()
            postWithFallback("/api/v2/torrents/delete", null, form)
        }
    }

    private fun fetchVersionInternal(): String {
        val req = Request.Builder()
            .url("$normalizedBaseUrl/api/v2/app/version")
            .header("Referer", normalizedBaseUrl)
            .get()
            .build()
        httpClient.newCall(req).execute().use { resp ->
            return if (resp.isSuccessful) resp.body?.string().orEmpty().trim() else "WebUI v2"
        }
    }

    private fun executeAuthedGet(path: String): String {
        val req = Request.Builder()
            .url("$normalizedBaseUrl$path")
            .header("Referer", normalizedBaseUrl)
            .get()
            .build()
        httpClient.newCall(req).execute().use { resp ->
            if (resp.code == 403) {
                reloginSync()
                httpClient.newCall(req).execute().use { retry ->
                    if (!retry.isSuccessful) error("HTTP ${retry.code} for $path")
                    return retry.body?.string().orEmpty()
                }
            }
            if (!resp.isSuccessful) error("HTTP ${resp.code} for $path")
            return resp.body?.string().orEmpty()
        }
    }

    private fun postWithFallback(primaryPath: String, fallbackPath: String?, form: FormBody) {
        val primaryReq = Request.Builder()
            .url("$normalizedBaseUrl$primaryPath")
            .header("Referer", normalizedBaseUrl)
            .post(form)
            .build()
        httpClient.newCall(primaryReq).execute().use { resp ->
            if (resp.code == 404 && fallbackPath != null) {
                val fbReq = Request.Builder()
                    .url("$normalizedBaseUrl$fallbackPath")
                    .header("Referer", normalizedBaseUrl)
                    .post(form)
                    .build()
                executeWithRelogin(fbReq)
                return
            }
            if (resp.code == 403) {
                reloginSync()
                executeWithRelogin(primaryReq)
                return
            }
            if (!resp.isSuccessful) error("HTTP ${resp.code} for $primaryPath")
        }
    }

    private fun executeWithRelogin(req: Request) {
        httpClient.newCall(req).execute().use { resp ->
            if (resp.code == 403) {
                reloginSync()
                httpClient.newCall(req).execute().use { retry ->
                    if (!retry.isSuccessful) error("HTTP ${retry.code} for ${req.url.encodedPath}")
                }
                return
            }
            if (!resp.isSuccessful) error("HTTP ${resp.code} for ${req.url.encodedPath}")
        }
    }

    private fun reloginSync() {
        val form = FormBody.Builder()
            .add("username", profile.username)
            .add("password", profile.password)
            .build()
        val req = Request.Builder()
            .url("$normalizedBaseUrl/api/v2/auth/login")
            .header("Referer", normalizedBaseUrl)
            .post(form)
            .build()
        httpClient.newCall(req).execute().use { resp ->
            val body = resp.body?.string().orEmpty().trim()
            if (!resp.isSuccessful || body.equals("Fails.", ignoreCase = true)) {
                error("Re-login failed (${resp.code})")
            }
        }
    }

    private fun buildHttpClient(trustSelfSigned: Boolean): OkHttpClient {
        val builder = OkHttpClient.Builder()
            .connectTimeout(12, TimeUnit.SECONDS)
            .readTimeout(20, TimeUnit.SECONDS)
            .cookieJar(object : CookieJar {
                override fun saveFromResponse(url: HttpUrl, cookies: List<Cookie>) {
                    val list = cookieStore.getOrPut(url.host) { mutableListOf() }
                    synchronized(list) {
                        for (c in cookies) {
                            list.removeAll { it.name == c.name }
                            list.add(c)
                        }
                    }
                }

                override fun loadForRequest(url: HttpUrl): List<Cookie> {
                    val list = cookieStore[url.host] ?: return emptyList()
                    synchronized(list) { return list.toList() }
                }
            })

        if (trustSelfSigned) {
            val trustAll = object : X509TrustManager {
                override fun checkClientTrusted(chain: Array<X509Certificate>, authType: String) = Unit
                override fun checkServerTrusted(chain: Array<X509Certificate>, authType: String) = Unit
                override fun getAcceptedIssuers(): Array<X509Certificate> = emptyArray()
            }
            val sslCtx = SSLContext.getInstance("TLS")
            sslCtx.init(null, arrayOf<TrustManager>(trustAll), SecureRandom())
            builder.sslSocketFactory(sslCtx.socketFactory, trustAll)
            builder.hostnameVerifier { _, _ -> true }
        }
        return builder.build()
    }

    companion object {
        internal fun mapRemoteState(raw: String): TorrentState = when (raw.lowercase()) {
            "downloading", "forceddl" -> TorrentState.DOWNLOADING
            "metadl", "forcedmetadl" -> TorrentState.METADATA
            "uploading", "forcedup", "stalledup" -> TorrentState.SEEDING
            "pauseddl", "stoppeddl" -> TorrentState.PAUSED
            "pausedup", "stoppedup" -> TorrentState.COMPLETED
            "checkingdl", "checkingup", "checkingresumedata", "allocating", "moving" -> TorrentState.CHECKING
            "queueddl", "queuedup" -> TorrentState.QUEUED
            "stalleddl" -> TorrentState.STALLED
            "error", "missingfiles" -> TorrentState.ERROR
            else -> TorrentState.QUEUED
        }
    }
}
