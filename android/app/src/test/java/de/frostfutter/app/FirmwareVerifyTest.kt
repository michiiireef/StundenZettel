package de.frostfutter.app

import org.junit.Assert.assertEquals
import org.junit.Assert.assertNotNull
import org.junit.Assert.assertNull
import org.junit.Test
import java.io.File
import java.security.MessageDigest

class FirmwareVerifyTest {
    private val bin = File("../../Messgeraet-Firmware-1.14.1.bin").readBytes()
    private val sha = MessageDigest.getInstance("SHA-256").digest(bin).joinToString("") { "%02x".format(it) }

    @Test fun passt() = assertNull(Firmware.verify(bin, "messgeraet", bin.size.toLong(), sha))
    @Test fun falscherTyp() = assertNotNull(Firmware.verify(bin, "frostfutter", bin.size.toLong(), sha))
    @Test fun falscheGroesse() = assertNotNull(Firmware.verify(bin, "messgeraet", bin.size + 1L, sha))
    @Test fun falscheSumme() = assertNotNull(Firmware.verify(bin, "messgeraet", bin.size.toLong(), "0".repeat(64)))
    @Test fun keinBild() { val d = bin.copyOf(); d[0] = 0; assertNotNull(Firmware.verify(d, "messgeraet", d.size.toLong(), MessageDigest.getInstance("SHA-256").digest(d).joinToString("") { "%02x".format(it) })) }
    @Test fun versionen() { assertEquals(true, Firmware.newer("1.14.0", "1.13.0")); assertEquals(false, Firmware.newer("1.13.0", "1.14.0")) }
}
