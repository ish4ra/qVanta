package io.github.ish4ra.qvanta

import io.github.ish4ra.qvanta.model.RemoteServerProfile
import io.github.ish4ra.qvanta.model.TorrentState
import io.github.ish4ra.qvanta.remote.QBitWebUiClient
import kotlinx.coroutines.test.runTest
import okhttp3.mockwebserver.MockResponse
import okhttp3.mockwebserver.MockWebServer
import org.junit.Assert.assertEquals
import org.junit.Assert.assertTrue
import org.junit.Test

class QBitWebUiClientTest {

    @Test
    fun authenticatesFetchesTorrentsAndFallsBackFromV5StopToV4Pause() = runTest {
        val server = MockWebServer()
        server.start()
        try {
            // 1) login + version
            server.enqueue(MockResponse().setResponseCode(200).addHeader("Set-Cookie", "SID=testcookie; Path=/").setBody("Ok."))
            server.enqueue(MockResponse().setResponseCode(200).setBody("v5.3.1.10"))
            // 2) fetchSnapshot: torrents/info + transfer/info
            server.enqueue(
                MockResponse().setResponseCode(200).setBody(
                    """
                    [
                      {
                        "hash": "abc123def456",
                        "name": "ubuntu-26.04-arm64.iso",
                        "state": "downloading",
                        "progress": 0.65,
                        "size": 4000000000,
                        "downloaded": 2600000000,
                        "uploaded": 500000000,
                        "dlspeed": 12500000,
                        "upspeed": 1200000,
                        "eta": 112,
                        "ratio": 0.19,
                        "num_seeds": 42,
                        "num_leechs": 18,
                        "save_path": "/downloads",
                        "seq_dl": true,
                        "added_on": 1766700000
                      }
                    ]
                    """.trimIndent()
                )
            )
            server.enqueue(
                MockResponse().setResponseCode(200).setBody("""{"dl_info_speed":12500000,"up_info_speed":1200000}""")
            )
            // 3) pause: v5 /torrents/stop returns 404 -> auto-falls back to v4 /torrents/pause 200
            server.enqueue(MockResponse().setResponseCode(404))
            server.enqueue(MockResponse().setResponseCode(200))

            val profile = RemoteServerProfile(
                id = "srv-1",
                name = "Home Desktop",
                baseUrl = server.url("").toString().trimEnd('/'),
                username = "admin",
                password = "secret"
            )
            val client = QBitWebUiClient(profile)

            val version = client.login().getOrThrow()
            assertEquals("v5.3.1.10", version)

            val snapshot = client.fetchSnapshot().getOrThrow()
            assertEquals(1, snapshot.torrents.size)
            val t = snapshot.torrents.first()
            assertEquals("abc123def456", t.id)
            assertEquals("ubuntu-26.04-arm64.iso", t.name)
            assertEquals(TorrentState.DOWNLOADING, t.state)
            assertTrue(t.sequentialDownload)
            assertEquals(12_500_000L, snapshot.downloadSpeedBytes)

            assertTrue(client.pause("abc123def456").isSuccess)

            // Verify cookie and v4 fallback paths
            val reqLogin = server.takeRequest()
            assertEquals("/api/v2/auth/login", reqLogin.path)
            val reqVer = server.takeRequest()
            assertEquals("/api/v2/app/version", reqVer.path)
            assertTrue(reqVer.getHeader("Cookie").orEmpty().contains("SID=testcookie"))
            server.takeRequest() // torrents/info
            server.takeRequest() // transfer/info
            assertEquals("/api/v2/torrents/stop", server.takeRequest().path)
            assertEquals("/api/v2/torrents/pause", server.takeRequest().path)
        } finally {
            server.shutdown()
        }
    }
}
