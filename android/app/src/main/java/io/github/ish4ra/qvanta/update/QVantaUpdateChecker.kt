package io.github.ish4ra.qvanta.update

import android.content.Context
import android.content.Intent
import android.net.Uri
import android.os.Build
import android.provider.Settings
import androidx.core.content.FileProvider
import io.github.ish4ra.qvanta.BuildConfig
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.withContext
import kotlinx.serialization.json.Json
import kotlinx.serialization.json.JsonArray
import kotlinx.serialization.json.JsonObject
import kotlinx.serialization.json.booleanOrNull
import kotlinx.serialization.json.contentOrNull
import kotlinx.serialization.json.jsonArray
import kotlinx.serialization.json.jsonObject
import kotlinx.serialization.json.jsonPrimitive
import kotlinx.serialization.json.longOrNull
import okhttp3.OkHttpClient
import okhttp3.Request
import java.io.File
import java.io.FileOutputStream
import java.security.MessageDigest
import java.util.concurrent.TimeUnit

data class AppUpdateInfo(
    val version: String,
    val tagName: String,
    val title: String,
    val releaseNotes: String,
    val htmlUrl: String,
    val isPrerelease: Boolean,
    val assetName: String?,
    val assetUrl: String?,
    val assetSizeBytes: Long,
    val sha256Url: String?
)

sealed interface UpdateUiState {
    data object Idle : UpdateUiState
    data object Checking : UpdateUiState
    data object LatestInstalled : UpdateUiState
    data class Available(val info: AppUpdateInfo) : UpdateUiState
    data class Downloading(
        val info: AppUpdateInfo,
        val downloadedBytes: Long,
        val totalBytes: Long,
        val status: String
    ) : UpdateUiState
    data class ReadyToInstall(
        val info: AppUpdateInfo,
        val apkFile: File,
        val sha256Verified: Boolean
    ) : UpdateUiState
    data class Error(val message: String, val info: AppUpdateInfo? = null) : UpdateUiState
}

enum class InstallLaunchResult {
    LAUNCHED,
    NEEDS_UNKNOWN_SOURCES_PERMISSION,
    FAILED
}

data class SemVer(
    val major: Int,
    val minor: Int,
    val patch: Int,
    val build: Int = 0,
    val prerelease: List<String> = emptyList()
) : Comparable<SemVer> {

    val isPrerelease: Boolean
        get() = prerelease.isNotEmpty()

    override fun compareTo(other: SemVer): Int {
        compareValues(major, other.major).let { if (it != 0) return it }
        compareValues(minor, other.minor).let { if (it != 0) return it }
        compareValues(patch, other.patch).let { if (it != 0) return it }
        compareValues(build, other.build).let { if (it != 0) return it }

        if (prerelease.isEmpty() && other.prerelease.isEmpty()) return 0
        if (prerelease.isEmpty()) return 1
        if (other.prerelease.isEmpty()) return -1

        val count = minOf(prerelease.size, other.prerelease.size)
        for (i in 0 until count) {
            val a = prerelease[i]
            val b = other.prerelease[i]
            val numA = a.toIntOrNull()
            val numB = b.toIntOrNull()
            val cmp = when {
                numA != null && numB != null -> numA.compareTo(numB)
                numA != null -> -1
                numB != null -> 1
                else -> a.compareTo(b, ignoreCase = true)
            }
            if (cmp != 0) return cmp
        }
        return prerelease.size.compareTo(other.prerelease.size)
    }

    companion object {
        fun parse(raw: String): SemVer? {
            var cleaned = raw.trim().removePrefix("v").removePrefix("V")
            val plusIdx = cleaned.indexOf('+')
            if (plusIdx >= 0) cleaned = cleaned.substring(0, plusIdx)
            val dashIdx = cleaned.indexOf('-')
            val corePart = if (dashIdx >= 0) cleaned.substring(0, dashIdx) else cleaned
            val prePart = if (dashIdx >= 0) cleaned.substring(dashIdx + 1) else ""

            val parts = corePart.split('.')
            if (parts.size !in 2..4) return null
            val nums = parts.map { it.toIntOrNull() ?: return null }
            if (nums.any { it < 0 }) return null

            val preTokens = if (prePart.isBlank()) {
                emptyList()
            } else {
                prePart.split('.').filter { it.isNotBlank() }
            }
            return SemVer(
                major = nums[0],
                minor = nums[1],
                patch = nums.getOrElse(2) { 0 },
                build = nums.getOrElse(3) { 0 },
                prerelease = preTokens
            )
        }

        fun isNewer(remote: String, current: String): Boolean {
            val r = parse(remote) ?: return false
            val c = parse(current) ?: return false
            return r > c
        }
    }
}

class QVantaUpdateChecker(
    private val releasesApiUrl: String = DEFAULT_RELEASES_API_URL,
    private val httpClient: OkHttpClient = defaultClient()
) {
    private val json = Json { ignoreUnknownKeys = true }

    suspend fun checkForUpdates(
        currentVersion: String = BuildConfig.VERSION_NAME,
        includePrereleases: Boolean = false,
        supportedAbis: List<String> = Build.SUPPORTED_ABIS.toList()
    ): Result<AppUpdateInfo?> = withContext(Dispatchers.IO) {
        runCatching {
            val req = Request.Builder()
                .url(releasesApiUrl)
                .header("Accept", "application/vnd.github+json")
                .header("X-GitHub-Api-Version", "2022-11-28")
                .header("User-Agent", "qVanta-Android/$currentVersion (+https://github.com/ish4ra/qVanta)")
                .build()

            httpClient.newCall(req).execute().use { resp ->
                if (!resp.isSuccessful) {
                    error("GitHub Releases returned HTTP ${resp.code}")
                }
                val body = resp.body?.string().orEmpty()
                parseReleasesJson(body, currentVersion, includePrereleases, supportedAbis)
            }
        }
    }

    fun parseReleasesJson(
        payload: String,
        currentVersion: String,
        includePrereleases: Boolean,
        supportedAbis: List<String>
    ): AppUpdateInfo? {
        val root = runCatching { json.parseToJsonElement(payload).jsonArray }.getOrNull() ?: return null
        var best: AppUpdateInfo? = null
        var bestVer: SemVer? = null

        for (elem in root) {
            val rel = runCatching { elem.jsonObject }.getOrNull() ?: continue
            if (rel["draft"]?.jsonPrimitive?.booleanOrNull == true) continue

            val tagName = rel["tag_name"]?.jsonPrimitive?.contentOrNull?.trim().orEmpty()
            if (tagName.isEmpty()) continue

            val normalizedVer = tagName.removePrefix("v").removePrefix("V")
            val parsedVer = SemVer.parse(normalizedVer) ?: continue
            val isPre = (rel["prerelease"]?.jsonPrimitive?.booleanOrNull == true) || parsedVer.isPrerelease
            if (isPre && !includePrereleases) continue

            val currentSemVer = SemVer.parse(currentVersion) ?: continue
            if (parsedVer <= currentSemVer) continue
            if (bestVer != null && parsedVer <= bestVer) continue

            val assets = rel["assets"]?.jsonArray ?: JsonArray(emptyList())
            val selectedAsset = selectApkAsset(assets, supportedAbis)

            bestVer = parsedVer
            best = AppUpdateInfo(
                version = normalizedVer,
                tagName = tagName,
                title = rel["name"]?.jsonPrimitive?.contentOrNull?.takeIf { it.isNotBlank() } ?: "qVanta $tagName",
                releaseNotes = rel["body"]?.jsonPrimitive?.contentOrNull?.trim().orEmpty(),
                htmlUrl = rel["html_url"]?.jsonPrimitive?.contentOrNull
                    ?: "https://github.com/ish4ra/qVanta/releases/tag/$tagName",
                isPrerelease = isPre,
                assetName = selectedAsset?.name,
                assetUrl = selectedAsset?.downloadUrl,
                assetSizeBytes = selectedAsset?.sizeBytes ?: 0L,
                sha256Url = selectedAsset?.sha256Url
            )
        }
        return best
    }

    suspend fun downloadAndVerifyApk(
        context: Context,
        info: AppUpdateInfo,
        onProgress: (downloadedBytes: Long, totalBytes: Long, status: String) -> Unit
    ): Result<Pair<File, Boolean>> = withContext(Dispatchers.IO) {
        runCatching {
            val assetUrl = info.assetUrl ?: error("No Android APK asset attached to ${info.tagName}")
            val assetName = info.assetName ?: "qVanta-${info.version}-android.apk"

            var expectedSha256: String? = null
            if (!info.sha256Url.isNullOrBlank()) {
                onProgress(0L, info.assetSizeBytes, "Fetching SHA-256 checksum...")
                val shaReq = Request.Builder()
                    .url(info.sha256Url)
                    .header("User-Agent", "qVanta-Android/${BuildConfig.VERSION_NAME}")
                    .build()
                httpClient.newCall(shaReq).execute().use { resp ->
                    if (!resp.isSuccessful) {
                        error("Unable to fetch SHA-256 checksum (HTTP ${resp.code})")
                    }
                    expectedSha256 = extractSha256Hex(resp.body?.string().orEmpty())
                        ?: error("Invalid SHA-256 checksum file format")
                }
            }

            val updatesDir = File(context.cacheDir, "updates").apply { mkdirs() }
            updatesDir.listFiles()?.forEach { stale ->
                if (stale.isFile && stale.name.endsWith(".apk", ignoreCase = true)) {
                    stale.delete()
                }
            }

            val safeName = File(assetName).name
            val targetFile = File(updatesDir, safeName)
            val digest = MessageDigest.getInstance("SHA-256")

            onProgress(0L, info.assetSizeBytes, "Downloading $safeName...")
            val dlReq = Request.Builder()
                .url(assetUrl)
                .header("User-Agent", "qVanta-Android/${BuildConfig.VERSION_NAME}")
                .build()

            httpClient.newCall(dlReq).execute().use { resp ->
                if (!resp.isSuccessful) {
                    error("APK download failed (HTTP ${resp.code})")
                }
                val body = resp.body ?: error("Empty download response")
                val totalBytes = body.contentLength().takeIf { it > 0L } ?: info.assetSizeBytes
                var downloaded = 0L
                val buffer = ByteArray(16 * 1024)

                body.byteStream().use { input ->
                    FileOutputStream(targetFile).use { output ->
                        var lastEmit = 0L
                        while (true) {
                            val read = input.read(buffer)
                            if (read < 0) break
                            output.write(buffer, 0, read)
                            digest.update(buffer, 0, read)
                            downloaded += read
                            val now = System.currentTimeMillis()
                            if (now - lastEmit >= 120L || downloaded == totalBytes) {
                                lastEmit = now
                                onProgress(downloaded, totalBytes, "Downloading $safeName...")
                            }
                        }
                        output.flush()
                    }
                }
            }

            onProgress(targetFile.length(), targetFile.length(), "Verifying SHA-256 checksum...")
            val actualSha = digest.digest().joinToString("") { "%02x".format(it) }
            val verified = if (expectedSha256 != null) {
                if (!actualSha.equals(expectedSha256, ignoreCase = true)) {
                    targetFile.delete()
                    error("SHA-256 checksum mismatch — download deleted for safety")
                }
                true
            } else {
                false
            }

            Pair(targetFile, verified)
        }
    }

    companion object {
        const val DEFAULT_RELEASES_API_URL =
            "https://api.github.com/repos/ish4ra/qVanta/releases?per_page=15"

        private val SHA256_REGEX = Regex("\\b([0-9a-fA-F]{64})\\b")

        private data class ApkAssetCandidate(
            val name: String,
            val downloadUrl: String,
            val sizeBytes: Long,
            val sha256Url: String?
        )

        private fun defaultClient(): OkHttpClient = OkHttpClient.Builder()
            .connectTimeout(15, TimeUnit.SECONDS)
            .readTimeout(60, TimeUnit.SECONDS)
            .followRedirects(true)
            .followSslRedirects(true)
            .build()

        fun extractSha256Hex(raw: String): String? =
            SHA256_REGEX.find(raw.trim())?.groupValues?.getOrNull(1)?.lowercase()

        private fun selectApkAsset(assets: JsonArray, supportedAbis: List<String>): ApkAssetCandidate? {
            val allObjects = assets.mapNotNull { runCatching { it.jsonObject }.getOrNull() }
            val apkObjects = allObjects.filter { obj ->
                val name = obj["name"]?.jsonPrimitive?.contentOrNull.orEmpty()
                val url = obj["browser_download_url"]?.jsonPrimitive?.contentOrNull.orEmpty()
                name.endsWith(".apk", ignoreCase = true) && url.startsWith("https://")
            }
            if (apkObjects.isEmpty()) return null

            val preferredSuffixes = buildList {
                for (abi in supportedAbis) {
                    when (abi.lowercase()) {
                        "arm64-v8a" -> add("-android-arm64-v8a.apk")
                        "armeabi-v7a" -> add("-android-armeabi-v7a.apk")
                        "x86_64" -> add("-android-x86_64.apk")
                    }
                }
                add("-android-universal.apk")
                add(".apk")
            }

            var chosen: JsonObject? = null
            for (suffix in preferredSuffixes) {
                chosen = apkObjects.firstOrNull { obj ->
                    obj["name"]?.jsonPrimitive?.contentOrNull?.endsWith(suffix, ignoreCase = true) == true
                }
                if (chosen != null) break
            }
            val selected = chosen ?: return null
            val name = selected["name"]?.jsonPrimitive?.contentOrNull ?: return null
            val downloadUrl = selected["browser_download_url"]?.jsonPrimitive?.contentOrNull ?: return null
            val sizeBytes = selected["size"]?.jsonPrimitive?.longOrNull ?: 0L
            val shaName = "$name.sha256"
            val shaUrl = allObjects.firstOrNull { obj ->
                obj["name"]?.jsonPrimitive?.contentOrNull?.equals(shaName, ignoreCase = true) == true
            }?.get("browser_download_url")?.jsonPrimitive?.contentOrNull?.takeIf { it.startsWith("https://") }

            return ApkAssetCandidate(
                name = name,
                downloadUrl = downloadUrl,
                sizeBytes = sizeBytes,
                sha256Url = shaUrl
            )
        }

        fun launchApkInstaller(context: Context, apkFile: File): InstallLaunchResult {
            if (!apkFile.exists()) return InstallLaunchResult.FAILED

            if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.O && !context.packageManager.canRequestPackageInstalls()) {
                val settingsIntent = Intent(
                    Settings.ACTION_MANAGE_UNKNOWN_APP_SOURCES,
                    Uri.parse("package:${context.packageName}")
                ).addFlags(Intent.FLAG_ACTIVITY_NEW_TASK)
                return runCatching {
                    context.startActivity(settingsIntent)
                    InstallLaunchResult.NEEDS_UNKNOWN_SOURCES_PERMISSION
                }.getOrDefault(InstallLaunchResult.FAILED)
            }

            val contentUri = runCatching {
                FileProvider.getUriForFile(context, "${context.packageName}.fileprovider", apkFile)
            }.getOrNull() ?: return InstallLaunchResult.FAILED

            val installIntent = Intent(Intent.ACTION_VIEW).apply {
                setDataAndType(contentUri, "application/vnd.android.package-archive")
                addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION)
                addFlags(Intent.FLAG_ACTIVITY_NEW_TASK)
            }
            return runCatching {
                context.startActivity(installIntent)
                InstallLaunchResult.LAUNCHED
            }.getOrDefault(InstallLaunchResult.FAILED)
        }
    }
}
