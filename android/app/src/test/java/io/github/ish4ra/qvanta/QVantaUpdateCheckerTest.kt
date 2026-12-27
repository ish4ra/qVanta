package io.github.ish4ra.qvanta

import io.github.ish4ra.qvanta.update.QVantaUpdateChecker
import io.github.ish4ra.qvanta.update.SemVer
import kotlinx.coroutines.test.runTest
import okhttp3.mockwebserver.MockResponse
import okhttp3.mockwebserver.MockWebServer
import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertNotNull
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Test

class QVantaUpdateCheckerTest {

    @Test
    fun semVerOrderingHandlesStableAndPrereleaseCorrectly() {
        assertTrue(SemVer.isNewer("v0.2.0", "0.2.0-beta.1"))
        assertTrue(SemVer.isNewer("0.2.0-beta.2", "0.2.0-beta.1"))
        assertTrue(SemVer.isNewer("0.2.0-beta.10", "0.2.0-beta.2"))
        assertTrue(SemVer.isNewer("0.2.0-rc.1", "0.2.0-beta.9"))
        assertTrue(SemVer.isNewer("0.2.1", "0.2.0"))
        assertFalse(SemVer.isNewer("0.2.0-beta.1", "0.2.0"))
        assertFalse(SemVer.isNewer("0.2.0", "0.2.0"))
    }

    @Test
    fun parseReleasesSelectsMatchingAbiAndRespectsBetaChannel() {
        val sampleJson = """
            [
              {
                "tag_name": "v0.3.0-draft.1",
                "name": "Draft",
                "draft": true,
                "prerelease": true,
                "assets": []
              },
              {
                "tag_name": "v0.2.1-beta.1",
                "name": "qVanta v0.2.1-beta.1",
                "draft": false,
                "prerelease": true,
                "body": "Beta notes",
                "html_url": "https://github.com/ish4ra/qVanta/releases/tag/v0.2.1-beta.1",
                "assets": [
                  {
                    "name": "qVanta-0.2.1-beta.1-android-arm64-v8a.apk",
                    "size": 17600000,
                    "browser_download_url": "https://github.com/ish4ra/qVanta/releases/download/v0.2.1-beta.1/qVanta-0.2.1-beta.1-android-arm64-v8a.apk"
                  },
                  {
                    "name": "qVanta-0.2.1-beta.1-android-arm64-v8a.apk.sha256",
                    "size": 108,
                    "browser_download_url": "https://github.com/ish4ra/qVanta/releases/download/v0.2.1-beta.1/qVanta-0.2.1-beta.1-android-arm64-v8a.apk.sha256"
                  }
                ]
              },
              {
                "tag_name": "v0.2.0",
                "name": "qVanta v0.2.0",
                "draft": false,
                "prerelease": false,
                "body": "Stable release",
                "html_url": "https://github.com/ish4ra/qVanta/releases/tag/v0.2.0",
                "assets": [
                  {
                    "name": "qVanta-0.2.0-android-armeabi-v7a.apk",
                    "size": 15400000,
                    "browser_download_url": "https://github.com/ish4ra/qVanta/releases/download/v0.2.0/qVanta-0.2.0-android-armeabi-v7a.apk"
                  },
                  {
                    "name": "qVanta-0.2.0-android-universal.apk",
                    "size": 47000000,
                    "browser_download_url": "https://github.com/ish4ra/qVanta/releases/download/v0.2.0/qVanta-0.2.0-android-universal.apk"
                  }
                ]
              }
            ]
        """.trimIndent()

        val checker = QVantaUpdateChecker()

        // Stable channel on 0.2.0-beta.1 gets 0.2.0 and falls back to universal for arm64
        val stable = checker.parseReleasesJson(sampleJson, "0.2.0-beta.1", includePrereleases = false, listOf("arm64-v8a"))
        assertNotNull(stable)
        assertEquals("0.2.0", stable!!.version)
        assertFalse(stable.isPrerelease)
        assertEquals("qVanta-0.2.0-android-universal.apk", stable.assetName)

        // Stable channel on 0.2.0 sees no update
        assertNull(checker.parseReleasesJson(sampleJson, "0.2.0", includePrereleases = false, listOf("arm64-v8a")))

        // Beta channel on 0.2.0 picks 0.2.1-beta.1 and matches arm64-v8a + sha256
        val beta = checker.parseReleasesJson(sampleJson, "0.2.0", includePrereleases = true, listOf("arm64-v8a", "armeabi-v7a"))
        assertNotNull(beta)
        assertEquals("0.2.1-beta.1", beta!!.version)
        assertTrue(beta.isPrerelease)
        assertEquals("qVanta-0.2.1-beta.1-android-arm64-v8a.apk", beta.assetName)
        assertNotNull(beta.sha256Url)
    }

    @Test
    fun checkForUpdatesFetchesFromMockGitHubServer() = runTest {
        val server = MockWebServer()
        server.enqueue(
            MockResponse()
                .setResponseCode(200)
                .setBody(
                    """
                    [
                      {
                        "tag_name": "v0.2.0",
                        "name": "qVanta v0.2.0",
                        "draft": false,
                        "prerelease": false,
                        "body": "Unified stable release",
                        "html_url": "https://github.com/ish4ra/qVanta/releases/tag/v0.2.0",
                        "assets": [
                          {
                            "name": "qVanta-0.2.0-android-arm64-v8a.apk",
                            "size": 17634334,
                            "browser_download_url": "https://github.com/ish4ra/qVanta/releases/download/v0.2.0/qVanta-0.2.0-android-arm64-v8a.apk"
                          }
                        ]
                      }
                    ]
                    """.trimIndent()
                )
        )
        server.start()
        try {
            val checker = QVantaUpdateChecker(releasesApiUrl = server.url("/repos/ish4ra/qVanta/releases").toString())
            val res = checker.checkForUpdates(
                currentVersion = "0.2.0-beta.1",
                includePrereleases = false,
                supportedAbis = listOf("arm64-v8a")
            )
            assertTrue(res.isSuccess)
            val info = res.getOrNull()
            assertNotNull(info)
            assertEquals("0.2.0", info!!.version)
            assertEquals("qVanta-0.2.0-android-arm64-v8a.apk", info.assetName)
        } finally {
            server.shutdown()
        }
    }

    @Test
    fun extractSha256HexParsesValidAndRejectsInvalid() {
        val digest = "de988ba5d1fd39b16d6a05a679b130411ecc39ce9d6f2d0799a363949f2953cd"
        assertEquals(digest, QVantaUpdateChecker.extractSha256Hex("${digest.uppercase()}  qVanta-0.2.0-android-arm64-v8a.apk\n"))
        assertNull(QVantaUpdateChecker.extractSha256Hex("invalid"))
    }
}
