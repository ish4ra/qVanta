package io.github.ish4ra.qvanta

import android.app.Application
import io.github.ish4ra.qvanta.data.QVantaPreferences
import io.github.ish4ra.qvanta.engine.NetworkSafetyGuard
import io.github.ish4ra.qvanta.engine.SequentialStreamServer
import io.github.ish4ra.qvanta.engine.StandaloneTorrentEngine

class QVantaApplication : Application() {
    lateinit var preferences: QVantaPreferences
        private set
    lateinit var standaloneEngine: StandaloneTorrentEngine
        private set
    lateinit var safetyGuard: NetworkSafetyGuard
        private set
    lateinit var streamServer: SequentialStreamServer
        private set

    override fun onCreate() {
        super.onCreate()
        preferences = QVantaPreferences(this)
        standaloneEngine = StandaloneTorrentEngine(this)
        safetyGuard = NetworkSafetyGuard(this)
        streamServer = SequentialStreamServer()
    }
}
