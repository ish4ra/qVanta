package io.github.ish4ra.qvanta.engine

import android.content.Context
import android.content.Intent
import android.content.IntentFilter
import android.net.ConnectivityManager
import android.net.Network
import android.net.NetworkCapabilities
import android.os.BatteryManager
import io.github.ish4ra.qvanta.model.SafetyGuardPolicy
import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.StateFlow
import kotlinx.coroutines.flow.asStateFlow

data class DeviceEnvironmentSnapshot(
    val hasInternet: Boolean = true,
    val isVpnActive: Boolean = false,
    val isWifiActive: Boolean = false,
    val isUnmetered: Boolean = false,
    val isCharging: Boolean = true,
    val batteryPercent: Int = 100
)

data class SafetyGuardDecision(
    val allowTransfers: Boolean,
    val blockReason: String? = null
)

object SafetyGuardEvaluator {
    fun evaluate(
        policy: SafetyGuardPolicy,
        env: DeviceEnvironmentSnapshot
    ): SafetyGuardDecision {
        if (!env.hasInternet) {
            return SafetyGuardDecision(false, "Offline — waiting for network")
        }
        if (policy.vpnOnlyKillSwitch && !env.isVpnActive) {
            return SafetyGuardDecision(false, "VPN Kill-Switch active — paused until VPN connects")
        }
        if (policy.wifiOnly && !env.isWifiActive) {
            return SafetyGuardDecision(false, "Wi-Fi Only mode — paused on cellular")
        }
        if (policy.unmeteredOnly && !env.isUnmetered) {
            return SafetyGuardDecision(false, "Metered connection — paused by policy")
        }
        if (policy.chargingOnly && !env.isCharging) {
            return SafetyGuardDecision(false, "Charging Only mode — paused on battery")
        }
        if (!env.isCharging && policy.pauseBelowBatteryPercent > 0 && env.batteryPercent <= policy.pauseBelowBatteryPercent) {
            return SafetyGuardDecision(
                false,
                "Battery at ${env.batteryPercent}% (≤ ${policy.pauseBelowBatteryPercent}%) — paused"
            )
        }
        return SafetyGuardDecision(true, null)
    }
}

class NetworkSafetyGuard(private val context: Context) {
    private val connectivityManager =
        context.getSystemService(Context.CONNECTIVITY_SERVICE) as ConnectivityManager

    private val _environment = MutableStateFlow(readCurrentSnapshot())
    val environment: StateFlow<DeviceEnvironmentSnapshot> = _environment.asStateFlow()

    private val callback = object : ConnectivityManager.NetworkCallback() {
        override fun onAvailable(network: Network) = refresh()
        override fun onLost(network: Network) = refresh()
        override fun onCapabilitiesChanged(network: Network, capabilities: NetworkCapabilities) = refresh()
    }

    private var registered = false

    fun startMonitoring() {
        if (registered) return
        runCatching {
            connectivityManager.registerDefaultNetworkCallback(callback)
            registered = true
        }
        refresh()
    }

    fun stopMonitoring() {
        if (!registered) return
        runCatching { connectivityManager.unregisterNetworkCallback(callback) }
        registered = false
    }

    fun refresh() {
        _environment.value = readCurrentSnapshot()
    }

    private fun readCurrentSnapshot(): DeviceEnvironmentSnapshot {
        val activeNetwork = connectivityManager.activeNetwork
        val caps = activeNetwork?.let { connectivityManager.getNetworkCapabilities(it) }

        // Check all networks for VPN transport as well so split-tunnel VPNs are recognized reliably
        val anyVpn = connectivityManager.allNetworks.any { net ->
            connectivityManager.getNetworkCapabilities(net)
                ?.hasTransport(NetworkCapabilities.TRANSPORT_VPN) == true
        }

        val batteryIntent = context.registerReceiver(null, IntentFilter(Intent.ACTION_BATTERY_CHANGED))
        val level = batteryIntent?.getIntExtra(BatteryManager.EXTRA_LEVEL, 100) ?: 100
        val scale = batteryIntent?.getIntExtra(BatteryManager.EXTRA_SCALE, 100)?.coerceAtLeast(1) ?: 100
        val status = batteryIntent?.getIntExtra(BatteryManager.EXTRA_STATUS, -1) ?: -1
        val isCharging = status == BatteryManager.BATTERY_STATUS_CHARGING ||
            status == BatteryManager.BATTERY_STATUS_FULL

        return DeviceEnvironmentSnapshot(
            hasInternet = caps?.hasCapability(NetworkCapabilities.NET_CAPABILITY_INTERNET) == true,
            isVpnActive = anyVpn || (caps?.hasTransport(NetworkCapabilities.TRANSPORT_VPN) == true),
            isWifiActive = caps?.hasTransport(NetworkCapabilities.TRANSPORT_WIFI) == true ||
                caps?.hasTransport(NetworkCapabilities.TRANSPORT_ETHERNET) == true,
            isUnmetered = caps?.hasCapability(NetworkCapabilities.NET_CAPABILITY_NOT_METERED) == true,
            isCharging = isCharging,
            batteryPercent = (level * 100) / scale
        )
    }
}
