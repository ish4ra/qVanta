package io.github.ish4ra.qvanta.engine

/**
 * qVanta Enhanced Edition Peer Intelligence ported to Android.
 * Detects known leecher, vampire, and abusive BitTorrent clients so the engine
 * can ban their IPs live via libtorrent's native `ip_filter`.
 */
object EnhancedPeerFilter {

    data class PeerEvaluation(
        val shouldBan: Boolean,
        val matchedRule: String? = null
    )

    private val defaultBadClientPatterns: List<Pair<String, Regex>> = listOf(
        "Xunlei / Thunder" to Regex("""(?i)(xunlei|thunder|^-xl00|^-sd01)"""),
        "QQDownload" to Regex("""(?i)(qqdownload|^-qd)"""),
        "Baidu Netdisk" to Regex("""(?i)(baidu|^-bd)"""),
        "Xfplay" to Regex("""(?i)(xfplay|^-xf)"""),
        "FlashGet" to Regex("""(?i)(flashget|^-fg)"""),
        "DL3760 / Vampire" to Regex("""(?i)(dl3760|dandanplay|cacaoweb|taipei|gt0002|anacrolix-leech)"""),
        "Fake / Spoofed Client" to Regex("""(?i)(^unknown\s*client|btstorm|hp/torrent|bitspirit\s*3\.6)""")
    )

    fun evaluateClient(
        clientName: String,
        extraBlockedPatterns: List<Regex> = emptyList()
    ): PeerEvaluation {
        val trimmed = clientName.trim()
        if (trimmed.isEmpty()) return PeerEvaluation(shouldBan = false)

        for ((label, regex) in defaultBadClientPatterns) {
            if (regex.containsMatchIn(trimmed)) {
                return PeerEvaluation(shouldBan = true, matchedRule = label)
            }
        }
        for (custom in extraBlockedPatterns) {
            if (custom.containsMatchIn(trimmed)) {
                return PeerEvaluation(shouldBan = true, matchedRule = "Custom Rule")
            }
        }
        return PeerEvaluation(shouldBan = false)
    }

    /**
     * Extracts bare IPv4 or IPv6 address from libtorrent endpoint strings such as
     * `"192.168.1.42:51413"`, `"[2001:db8::1]:6881"`, or `"203.0.113.10"`.
     */
    fun extractBareIp(endpoint: String): String? {
        val cleaned = endpoint.trim()
        if (cleaned.isEmpty()) return null
        if (cleaned.startsWith("[")) {
            val endBracket = cleaned.indexOf(']')
            if (endBracket > 1) return cleaned.substring(1, endBracket)
            return null
        }
        val colonCount = cleaned.count { it == ':' }
        return when {
            colonCount == 0 -> cleaned
            colonCount == 1 -> cleaned.substringBefore(':').takeIf { it.isNotBlank() }
            else -> cleaned // bare IPv6 without brackets
        }
    }
}
