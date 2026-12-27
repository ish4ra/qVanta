package io.github.ish4ra.qvanta

import io.github.ish4ra.qvanta.engine.DeviceEnvironmentSnapshot
import io.github.ish4ra.qvanta.engine.SafetyGuardEvaluator
import io.github.ish4ra.qvanta.model.SafetyGuardPolicy
import org.junit.Assert.assertFalse
import org.junit.Assert.assertNotNull
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Test

class NetworkSafetyGuardTest {

    @Test
    fun vpnKillSwitchBlocksTransfersImmediatelyWhenVpnDrops() {
        val policy = SafetyGuardPolicy(vpnOnlyKillSwitch = true)
        val withoutVpn = DeviceEnvironmentSnapshot(hasInternet = true, isVpnActive = false, isWifiActive = true)
        val withVpn = withoutVpn.copy(isVpnActive = true)

        val blocked = SafetyGuardEvaluator.evaluate(policy, withoutVpn)
        assertFalse(blocked.allowTransfers)
        assertTrue(blocked.blockReason!!.contains("VPN", ignoreCase = true))

        val allowed = SafetyGuardEvaluator.evaluate(policy, withVpn)
        assertTrue(allowed.allowTransfers)
        assertNull(allowed.blockReason)
    }

    @Test
    fun enforcesWifiOnlyUnmeteredAndBatteryPolicies() {
        val wifiDecision = SafetyGuardEvaluator.evaluate(
            SafetyGuardPolicy(wifiOnly = true),
            DeviceEnvironmentSnapshot(hasInternet = true, isWifiActive = false)
        )
        assertFalse(wifiDecision.allowTransfers)

        val meteredDecision = SafetyGuardEvaluator.evaluate(
            SafetyGuardPolicy(unmeteredOnly = true),
            DeviceEnvironmentSnapshot(hasInternet = true, isUnmetered = false)
        )
        assertFalse(meteredDecision.allowTransfers)

        val lowBatteryDecision = SafetyGuardEvaluator.evaluate(
            SafetyGuardPolicy(pauseBelowBatteryPercent = 20),
            DeviceEnvironmentSnapshot(hasInternet = true, isCharging = false, batteryPercent = 18)
        )
        assertFalse(lowBatteryDecision.allowTransfers)
        assertNotNull(lowBatteryDecision.blockReason)

        val chargingOverridesLowBattery = SafetyGuardEvaluator.evaluate(
            SafetyGuardPolicy(pauseBelowBatteryPercent = 20),
            DeviceEnvironmentSnapshot(hasInternet = true, isCharging = true, batteryPercent = 12)
        )
        assertTrue(chargingOverridesLowBattery.allowTransfers)
    }
}
