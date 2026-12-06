package com.templatex.android

import org.junit.Assert.*
import org.junit.Test

class TXControlsTest {
    @Test fun seekBarTicksRespectNegativeFractionalRangeAndUnalignedEnd() {
        val range = TXSliderRange(-1.5, 0.6, 0.25)
        assertEquals(8, range.ticks)
        assertEquals(0.5, range.valueAt(range.ticks), 0.0)
        assertEquals(-1.25, range.valueAt(range.progressAt(-1.29)), 0.0)
        assertEquals(range.ticks, range.progressAt(100.0))
        val continuous = TXSliderRange(-0.75, 1.25, null)
        assertEquals(0.375, continuous.valueAt(continuous.progressAt(0.375)), 0.000002)
        val constant = TXSliderRange(3.5, 3.5, null)
        assertEquals(3.5, constant.valueAt(constant.progressAt(8.0)), 0.0)
    }

    @Test fun typedControlsRestoreDefaultsAndPreserveFractionalValues() {
        val properties = TXGeneratedNodeProperties()
        properties.apply("Divider", "props", "orientation", "vertical")
        assertEquals("vertical", properties.dividerProperties.orientation)
        properties.apply("Divider", "props", "color", null)
        assertEquals("#E5E5E5", properties.dividerProperties.color)
        properties.apply("Switch", "props", "checked", true)
        assertTrue(properties.switchProperties.checked)
        properties.apply("Slider", "props", "value", -0.25)
        properties.apply("Slider", "props", "step", 0.125)
        assertEquals(-0.25, properties.sliderProperties.value, 0.0)
        assertEquals(0.125, properties.sliderProperties.step!!, 0.0)
        properties.apply("Slider", "props", "step", null)
        assertNull(properties.sliderProperties.step)
        assertEquals("", properties.textFieldProperties.value)
    }
}
