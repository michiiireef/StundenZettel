package de.frostfutter.app

import android.annotation.SuppressLint
import android.bluetooth.BluetoothDevice
import android.bluetooth.BluetoothGatt
import android.bluetooth.BluetoothGattCallback
import android.bluetooth.BluetoothGattCharacteristic
import android.bluetooth.BluetoothGattDescriptor
import android.bluetooth.BluetoothManager
import android.bluetooth.BluetoothProfile
import android.bluetooth.le.ScanCallback
import android.bluetooth.le.ScanFilter
import android.bluetooth.le.ScanResult
import android.bluetooth.le.ScanSettings
import android.content.Context
import android.os.Build
import android.os.Handler
import android.os.Looper
import android.os.ParcelUuid
import org.json.JSONObject
import java.util.UUID

/**
 * Bluetooth-LE-Verbindung zum Automaten (Dienst der Firmware, siehe src/ble.cpp).
 * Alle Rückrufe kommen auf dem Haupt-Thread an. Berechtigungen prüft der Aufrufer.
 */
@SuppressLint("MissingPermission")
class BleClient(private val ctx: Context) {
    companion object {
        val SVC: UUID = UUID.fromString("6e7f0001-f2a1-4c3b-9d1e-46726f737431")
        val INFO: UUID = UUID.fromString("6e7f0002-f2a1-4c3b-9d1e-46726f737431")
        val WIFI: UUID = UUID.fromString("6e7f0003-f2a1-4c3b-9d1e-46726f737431")
        val CCCD: UUID = UUID.fromString("00002902-0000-1000-8000-00805f9b34fb")
    }

    private val ui = Handler(Looper.getMainLooper())
    private val adapter = ctx.getSystemService(BluetoothManager::class.java)?.adapter
    private var scanCb: ScanCallback? = null
    private var gatt: BluetoothGatt? = null

    var onInfo: ((JSONObject) -> Unit)? = null
    var onState: ((String) -> Unit)? = null   // "connected", "disconnected", "error"

    val available get() = adapter != null
    val enabled get() = adapter?.isEnabled == true

    fun scan(onFound: (BluetoothDevice, String) -> Unit) {
        stopScan()
        val sc = adapter?.bluetoothLeScanner ?: return
        val cb = object : ScanCallback() {
            override fun onScanResult(type: Int, r: ScanResult) {
                val name = r.scanRecord?.deviceName ?: r.device.name ?: "Frostfutter"
                ui.post { onFound(r.device, name) }
            }
        }
        scanCb = cb
        sc.startScan(
            listOf(ScanFilter.Builder().setServiceUuid(ParcelUuid(SVC)).build()),
            ScanSettings.Builder().setScanMode(ScanSettings.SCAN_MODE_LOW_LATENCY).build(),
            cb
        )
    }

    fun stopScan() {
        scanCb?.let { runCatching { adapter?.bluetoothLeScanner?.stopScan(it) } }
        scanCb = null
    }

    fun connect(dev: BluetoothDevice) {
        close()
        gatt = dev.connectGatt(ctx, false, cb, BluetoothDevice.TRANSPORT_LE)
    }

    fun close() {
        gatt?.let { runCatching { it.disconnect(); it.close() } }
        gatt = null
    }

    fun writeWifi(ssid: String, pass: String, key: String): Boolean {
        val g = gatt ?: return false
        val ch = g.getService(SVC)?.getCharacteristic(WIFI) ?: return false
        val data = JSONObject().put("ssid", ssid).put("pass", pass).put("key", key).toString().toByteArray()
        return if (Build.VERSION.SDK_INT >= 33)
            g.writeCharacteristic(ch, data, BluetoothGattCharacteristic.WRITE_TYPE_DEFAULT) == android.bluetooth.BluetoothStatusCodes.SUCCESS
        else {
            @Suppress("DEPRECATION")
            ch.value = data
            ch.writeType = BluetoothGattCharacteristic.WRITE_TYPE_DEFAULT
            @Suppress("DEPRECATION")
            g.writeCharacteristic(ch)
        }
    }

    private fun handle(value: ByteArray?) {
        val s = value?.toString(Charsets.UTF_8) ?: return
        val j = runCatching { JSONObject(s) }.getOrNull() ?: return
        ui.post { onInfo?.invoke(j) }
    }

    private val cb = object : BluetoothGattCallback() {
        override fun onConnectionStateChange(g: BluetoothGatt, status: Int, newState: Int) {
            if (newState == BluetoothProfile.STATE_CONNECTED) {
                ui.post { onState?.invoke("connected") }
                if (!g.requestMtu(247)) g.discoverServices()
            } else if (newState == BluetoothProfile.STATE_DISCONNECTED) {
                ui.post { onState?.invoke(if (status == 0) "disconnected" else "error") }
            }
        }

        override fun onMtuChanged(g: BluetoothGatt, mtu: Int, status: Int) {
            g.discoverServices()
        }

        override fun onServicesDiscovered(g: BluetoothGatt, status: Int) {
            val ch = g.getService(SVC)?.getCharacteristic(INFO)
            if (ch == null) {
                ui.post { onState?.invoke("error") }
                return
            }
            g.setCharacteristicNotification(ch, true)
            val d = ch.getDescriptor(CCCD)
            if (d == null) {
                g.readCharacteristic(ch)
                return
            }
            if (Build.VERSION.SDK_INT >= 33) g.writeDescriptor(d, BluetoothGattDescriptor.ENABLE_NOTIFICATION_VALUE)
            else {
                @Suppress("DEPRECATION")
                d.value = BluetoothGattDescriptor.ENABLE_NOTIFICATION_VALUE
                @Suppress("DEPRECATION")
                g.writeDescriptor(d)
            }
        }

        override fun onDescriptorWrite(g: BluetoothGatt, d: BluetoothGattDescriptor, status: Int) {
            g.getService(SVC)?.getCharacteristic(INFO)?.let { g.readCharacteristic(it) }
        }

        // Android 13+
        override fun onCharacteristicRead(g: BluetoothGatt, ch: BluetoothGattCharacteristic, value: ByteArray, status: Int) =
            handle(value)

        override fun onCharacteristicChanged(g: BluetoothGatt, ch: BluetoothGattCharacteristic, value: ByteArray) =
            handle(value)

        // bis Android 12
        @Deprecated("Android < 13")
        override fun onCharacteristicRead(g: BluetoothGatt, ch: BluetoothGattCharacteristic, status: Int) {
            @Suppress("DEPRECATION")
            handle(ch.value)
        }

        @Deprecated("Android < 13")
        override fun onCharacteristicChanged(g: BluetoothGatt, ch: BluetoothGattCharacteristic) {
            @Suppress("DEPRECATION")
            handle(ch.value)
        }
    }
}
