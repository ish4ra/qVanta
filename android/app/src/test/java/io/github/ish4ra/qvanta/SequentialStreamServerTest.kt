package io.github.ish4ra.qvanta

import io.github.ish4ra.qvanta.engine.SequentialStreamServer
import org.junit.Assert.assertEquals
import org.junit.Assert.assertTrue
import org.junit.Test
import java.io.File
import java.net.HttpURLConnection
import java.net.URL

class SequentialStreamServerTest {

    @Test
    fun servesFullContentAndHttp206PartialRangesOverLoopback() {
        val tempFile = File.createTempFile("qvanta-stream-", ".mp4")
        val payload = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ"
        tempFile.writeText(payload)

        val server = SequentialStreamServer()
        try {
            val streamUrl = server.registerFile(tempFile)
            assertTrue(streamUrl.startsWith("http://127.0.0.1:"))

            // Full HTTP 200 read
            val fullConn = (URL(streamUrl).openConnection() as HttpURLConnection).apply {
                requestMethod = "GET"
            }
            assertEquals(200, fullConn.responseCode)
            assertEquals("video/mp4", fullConn.contentType)
            assertEquals(payload, fullConn.inputStream.bufferedReader().readText())
            fullConn.disconnect()

            // RFC 7233 HTTP 206 Partial Content read
            val rangeConn = (URL(streamUrl).openConnection() as HttpURLConnection).apply {
                requestMethod = "GET"
                setRequestProperty("Range", "bytes=10-19")
            }
            assertEquals(206, rangeConn.responseCode)
            assertEquals("bytes 10-19/${payload.length}", rangeConn.getHeaderField("Content-Range"))
            assertEquals("ABCDEFGHIJ", rangeConn.inputStream.bufferedReader().readText())
            rangeConn.disconnect()

            // Invalid range returns 416
            val badRangeConn = (URL(streamUrl).openConnection() as HttpURLConnection).apply {
                requestMethod = "GET"
                setRequestProperty("Range", "bytes=999-1200")
            }
            assertEquals(416, badRangeConn.responseCode)
            badRangeConn.disconnect()
        } finally {
            server.stop()
            tempFile.delete()
        }
    }
}
