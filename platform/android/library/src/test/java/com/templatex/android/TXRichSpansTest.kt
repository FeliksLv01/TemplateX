package com.templatex.android

import org.json.JSONArray
import org.junit.Assert.*
import org.junit.Test

class TXRichSpansTest {
    @Test fun typedMutationPreservesRunsAndClearsOnRemoval() {
        val properties = TXGeneratedNodeProperties()
        val input = JSONArray("""[{"type":"text","text":"Read","fontWeight":700,"action":"open"},{"type":"image","url":"icon","width":16,"height":18,"align":"center"}]""")
        assertEquals(TXGeneratedUpdate.COMPONENT, properties.apply("RichText", "props", "spans", input))
        val spans = requireNotNull(properties.richTextProperties.spans)
        assertEquals(listOf("Read", ""), spans.map { it.text })
        assertEquals("open", spans[0].action)
        assertEquals(700, spans[0].weight)
        assertEquals("center", spans[1].align)
        assertEquals(18.0, spans[1].height, 0.0)
        properties.apply("RichText", "props", "spans", null)
        assertNull(properties.richTextProperties.spans)
    }
}
