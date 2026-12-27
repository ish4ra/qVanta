package io.github.ish4ra.qvanta.engine

import android.app.Notification
import android.app.NotificationChannel
import android.app.NotificationManager
import android.app.PendingIntent
import android.app.Service
import android.content.Context
import android.content.Intent
import android.content.pm.ServiceInfo
import android.os.Build
import android.os.IBinder
import androidx.core.app.NotificationCompat
import io.github.ish4ra.qvanta.MainActivity
import io.github.ish4ra.qvanta.QVantaApplication
import io.github.ish4ra.qvanta.R
import io.github.ish4ra.qvanta.model.ByteFormatter
import kotlinx.coroutines.CoroutineScope
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.SupervisorJob
import kotlinx.coroutines.cancel
import kotlinx.coroutines.delay
import kotlinx.coroutines.isActive
import kotlinx.coroutines.launch

/**
 * Android 14/15/16 `dataSync` Foreground Service keeping standalone libtorrent transfers
 * alive reliably in the background with live transfer speed notification actions.
 */
class QVantaTorrentService : Service() {

    private val scope = CoroutineScope(SupervisorJob() + Dispatchers.Default)

    override fun onCreate() {
        super.onCreate()
        ensureChannel()
    }

    override fun onStartCommand(intent: Intent?, flags: Int, startId: Int): Int {
        val app = application as QVantaApplication
        when (intent?.action) {
            ACTION_PAUSE_ALL -> app.standaloneEngine.pauseAll()
            ACTION_RESUME_ALL -> app.standaloneEngine.resumeAll()
            ACTION_STOP_SERVICE -> {
                stopForeground(STOP_FOREGROUND_REMOVE)
                stopSelf()
                return START_NOT_STICKY
            }
        }

        val notif = buildNotification(dlRate = 0L, ulRate = 0L, activeCount = 0)
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.Q) {
            startForeground(
                NOTIFICATION_ID,
                notif,
                ServiceInfo.FOREGROUND_SERVICE_TYPE_DATA_SYNC
            )
        } else {
            startForeground(NOTIFICATION_ID, notif)
        }

        scope.launch {
            val nm = getSystemService(Context.NOTIFICATION_SERVICE) as NotificationManager
            while (isActive) {
                val engine = app.standaloneEngine
                val dl = engine.sessionDownloadRate()
                val ul = engine.sessionUploadRate()
                val active = engine.snapshotTorrents().count { it.state.isActive }
                nm.notify(NOTIFICATION_ID, buildNotification(dl, ul, active))
                delay(2_000L)
            }
        }

        return START_STICKY
    }

    override fun onDestroy() {
        scope.cancel()
        super.onDestroy()
    }

    override fun onBind(intent: Intent?): IBinder? = null

    private fun ensureChannel() {
        val nm = getSystemService(Context.NOTIFICATION_SERVICE) as NotificationManager
        val channel = NotificationChannel(
            CHANNEL_ID,
            getString(R.string.notif_channel_transfers),
            NotificationManager.IMPORTANCE_LOW
        ).apply {
            description = getString(R.string.notif_channel_transfers_desc)
            setShowBadge(false)
        }
        nm.createNotificationChannel(channel)
    }

    private fun buildNotification(dlRate: Long, ulRate: Long, activeCount: Int): Notification {
        val openIntent = PendingIntent.getActivity(
            this,
            0,
            Intent(this, MainActivity::class.java).addFlags(Intent.FLAG_ACTIVITY_SINGLE_TOP),
            PendingIntent.FLAG_IMMUTABLE or PendingIntent.FLAG_UPDATE_CURRENT
        )
        val pauseIntent = PendingIntent.getService(
            this,
            1,
            Intent(this, QVantaTorrentService::class.java).setAction(ACTION_PAUSE_ALL),
            PendingIntent.FLAG_IMMUTABLE or PendingIntent.FLAG_UPDATE_CURRENT
        )
        val resumeIntent = PendingIntent.getService(
            this,
            2,
            Intent(this, QVantaTorrentService::class.java).setAction(ACTION_RESUME_ALL),
            PendingIntent.FLAG_IMMUTABLE or PendingIntent.FLAG_UPDATE_CURRENT
        )

        val speedSummary = "↓ ${ByteFormatter.formatSpeed(dlRate)}  ·  ↑ ${ByteFormatter.formatSpeed(ulRate)}"
        val title = if (activeCount > 0) "qVanta · $activeCount active" else "qVanta · Engine Ready"

        return NotificationCompat.Builder(this, CHANNEL_ID)
            .setSmallIcon(R.mipmap.ic_launcher)
            .setContentTitle(title)
            .setContentText(speedSummary)
            .setOngoing(true)
            .setOnlyAlertOnce(true)
            .setContentIntent(openIntent)
            .addAction(0, "Pause All", pauseIntent)
            .addAction(0, "Resume All", resumeIntent)
            .build()
    }

    companion object {
        const val CHANNEL_ID = "qvanta_transfers"
        const val NOTIFICATION_ID = 7001
        const val ACTION_PAUSE_ALL = "io.github.ish4ra.qvanta.ACTION_PAUSE_ALL"
        const val ACTION_RESUME_ALL = "io.github.ish4ra.qvanta.ACTION_RESUME_ALL"
        const val ACTION_STOP_SERVICE = "io.github.ish4ra.qvanta.ACTION_STOP_SERVICE"

        fun start(context: Context) {
            val intent = Intent(context, QVantaTorrentService::class.java)
            runCatching {
                context.startForegroundService(intent)
            }
        }
    }
}
