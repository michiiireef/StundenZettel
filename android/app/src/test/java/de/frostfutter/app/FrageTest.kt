package de.frostfutter.app

import org.junit.Assert.assertEquals
import org.junit.Test

class FrageTest {
    @Test fun teilt() {
        assertEquals("KH jetzt messen?" to "Das Gerät pumpt dafür.", frageTeile("KH jetzt messen? Das Gerät pumpt dafür."))
        assertEquals("Röhrchen leer?" to "Zeile", frageTeile("Röhrchen leer?\n\nZeile"))
        assertEquals(null to "Löschen?", frageTeile("Löschen?"))
        assertEquals(null to "", frageTeile(""))
    }
}
