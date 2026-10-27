package com.templatex.android

enum class TXLogLevel { WARNING, ERROR }

object TXLogging {
    /** Process-wide logger; null disables. Callback may run concurrently and must not touch UI. */
    @JvmStatic fun setLogCallback(callback: ((TXLogLevel, String) -> Unit)?): Boolean =
        TXTemplateEngine.setLogCallback(callback)
}
