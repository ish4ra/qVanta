package io.github.ish4ra.qvanta

import io.github.ish4ra.qvanta.engine.EnhancedPeerFilter
import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Test

class EnhancedPeerFilterTest {

    @Test
    fun detectsKnownLeecherAndVampireClients() {
        val badClients = listOf(
            "Xunlei 0.0.1.8",
            "-XL0018-",
            "Thunder/7.9",
            "QQDownload 4.2",
            "Baidu Netdisk",
            "Xfplay 9.1",
            "DL3760",
            "FlashGet 3.7"
        )
        for (client in badClients) {
            val result = EnhancedPeerFilter.evaluateClient(client)
            assertTrue("Expected ban for $client", result.shouldBan)
        }
    }

    @Test
    fun allowsLegitimateOpenSourceClients() {
        val goodClients = listOf(
            "qVanta/0.2.0",
            "qBittorrent/5.1.0",
            "Transmission 4.0.6",
            "Deluge 2.1.1",
            "libtorrent 2.0.11",
            "LibreTorrent 4.2"
        )
        for (client in goodClients) {
            val result = EnhancedPeerFilter.evaluateClient(client)
            assertFalse("Unexpected ban for $client", result.shouldBan)
        }
    }

    @Test
    fun extractsIpv4AndIpv6EndpointsCleanly() {
        assertEquals("198.51.100.24", EnhancedPeerFilter.extractBareIp("198.51.100.24:51413"))
        assertEquals("203.0.113.7", EnhancedPeerFilter.extractBareIp("203.0.113.7"))
        assertEquals("2001:db8::42", EnhancedPeerFilter.extractBareIp("[2001:db8::42]:6881"))
        assertEquals("2001:db8::42", EnhancedPeerFilter.extractBareIp("2001:db8::42"))
        assertNull(EnhancedPeerFilter.extractBareIp("   "))
    }
}
