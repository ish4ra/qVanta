package io.github.ish4ra.qvanta.engine

import java.io.BufferedReader
import java.io.File
import java.io.InputStreamReader
import java.io.RandomAccessFile
import java.net.InetAddress
import java.net.ServerSocket
import java.net.Socket
import java.util.UUID
import java.util.concurrent.ConcurrentHashMap
import java.util.concurrent.Executors
import java.util.concurrent.atomic.AtomicBoolean

/**
 * Lightweight local loopback (`127.0.0.1`) HTTP/1.1 Range server (RFC 7233)
 * enabling sequential video & audio torrent playback directly in VLC, mpv-android,
 * Nova Video Player, or Android TV players.
 */
class SequentialStreamServer {
    private val running = AtomicBoolean(false)
    private val registeredFiles = ConcurrentHashMap<String, File>()
    private val executor = Executors.newCachedThreadPool()
    private var serverSocket: ServerSocket? = null

    val port: Int
        get() = serverSocket?.localPort ?: -1

    fun start(): Int {
        if (running.compareAndSet(false, true)) {
            val socket = ServerSocket(0, 16, InetAddress.getByName("127.0.0.1"))
            serverSocket = socket
            executor.execute { acceptLoop(socket) }
        }
        return port
    }

    fun registerFile(file: File): String {
        val activePort = start()
        val token = UUID.randomUUID().toString()
        registeredFiles[token] = file
        val safeName = file.name.replace(Regex("[^A-Za-z0-9._-]"), "_")
        return "http://127.0.0.1:$activePort/stream/$token/$safeName"
    }

    fun stop() {
        running.set(false)
        runCatching { serverSocket?.close() }
        serverSocket = null
        registeredFiles.clear()
    }

    private fun acceptLoop(socket: ServerSocket) {
        while (running.get() && !socket.isClosed) {
            val client = runCatching { socket.accept() }.getOrNull() ?: break
            executor.execute { handleClient(client) }
        }
    }

    private fun handleClient(socket: Socket) {
        socket.use { conn ->
            conn.soTimeout = 15_000
            val reader = BufferedReader(InputStreamReader(conn.getInputStream(), Charsets.ISO_8859_1))
            val out = conn.getOutputStream()

            val requestLine = reader.readLine() ?: return
            val parts = requestLine.split(' ')
            if (parts.size < 2) return
            val method = parts[0].uppercase()
            val rawPath = parts[1].substringBefore('?')

            var rangeHeader: String? = null
            while (true) {
                val line = reader.readLine() ?: break
                if (line.isEmpty()) break
                if (line.startsWith("Range:", ignoreCase = true)) {
                    rangeHeader = line.substringAfter(':').trim()
                }
            }

            if (method != "GET" && method != "HEAD") {
                out.write("HTTP/1.1 405 Method Not Allowed\r\nConnection: close\r\n\r\n".toByteArray())
                return
            }

            val segments = rawPath.split('/').filter { it.isNotEmpty() }
            val file = if (segments.size >= 2 && segments[0] == "stream") {
                registeredFiles[segments[1]]
            } else {
                null
            }

            if (file == null || !file.exists() || !file.isFile) {
                out.write("HTTP/1.1 404 Not Found\r\nContent-Length: 0\r\nConnection: close\r\n\r\n".toByteArray())
                return
            }

            val totalLen = file.length()
            val contentType = guessMimeType(file.name)
            val parsedRange = parseRange(rangeHeader, totalLen)

            if (rangeHeader != null && parsedRange == null) {
                val hdr = "HTTP/1.1 416 Range Not Satisfiable\r\n" +
                    "Content-Range: bytes */$totalLen\r\n" +
                    "Connection: close\r\n\r\n"
                out.write(hdr.toByteArray())
                return
            }

            val start = parsedRange?.first ?: 0L
            val end = parsedRange?.second ?: (totalLen - 1L).coerceAtLeast(0L)
            val contentLength = if (totalLen == 0L) 0L else (end - start + 1L)

            val headerBuilder = StringBuilder()
            if (parsedRange != null && totalLen > 0L) {
                headerBuilder.append("HTTP/1.1 206 Partial Content\r\n")
                headerBuilder.append("Content-Range: bytes $start-$end/$totalLen\r\n")
            } else {
                headerBuilder.append("HTTP/1.1 200 OK\r\n")
            }
            headerBuilder.append("Content-Type: $contentType\r\n")
            headerBuilder.append("Accept-Ranges: bytes\r\n")
            headerBuilder.append("Content-Length: $contentLength\r\n")
            headerBuilder.append("Connection: close\r\n\r\n")
            out.write(headerBuilder.toString().toByteArray(Charsets.ISO_8859_1))

            if (method == "HEAD" || contentLength <= 0L) {
                out.flush()
                return
            }

            RandomAccessFile(file, "r").use { raf ->
                raf.seek(start)
                val buffer = ByteArray(64 * 1024)
                var remaining = contentLength
                while (remaining > 0L) {
                    val toRead = minOf(buffer.size.toLong(), remaining).toInt()
                    val read = raf.read(buffer, 0, toRead)
                    if (read <= 0) break
                    out.write(buffer, 0, read)
                    remaining -= read
                }
                out.flush()
            }
        }
    }

    companion object {
        internal fun parseRange(header: String?, totalLength: Long): Pair<Long, Long>? {
            if (header.isNullOrBlank() || !header.startsWith("bytes=")) return null
            if (totalLength <= 0L) return null
            val spec = header.removePrefix("bytes=").substringBefore(',').trim()
            val dash = spec.indexOf('-')
            if (dash < 0) return null
            val startStr = spec.substring(0, dash).trim()
            val endStr = spec.substring(dash + 1).trim()

            return if (startStr.isEmpty()) {
                val suffix = endStr.toLongOrNull() ?: return null
                if (suffix <= 0L) return null
                val start = (totalLength - suffix).coerceAtLeast(0L)
                start to (totalLength - 1L)
            } else {
                val start = startStr.toLongOrNull() ?: return null
                if (start < 0L || start >= totalLength) return null
                val end = if (endStr.isEmpty()) {
                    totalLength - 1L
                } else {
                    (endStr.toLongOrNull() ?: return null).coerceAtMost(totalLength - 1L)
                }
                if (end < start) return null
                start to end
            }
        }

        internal fun guessMimeType(fileName: String): String = when (fileName.substringAfterLast('.', "").lowercase()) {
            "mp4", "m4v" -> "video/mp4"
            "mkv" -> "video/x-matroska"
            "webm" -> "video/webm"
            "avi" -> "video/x-msvideo"
            "mov" -> "video/quicktime"
            "mp3" -> "audio/mpeg"
            "flac" -> "audio/flac"
            "ogg", "opus" -> "audio/ogg"
            else -> "application/octet-stream"
        }
    }
}
