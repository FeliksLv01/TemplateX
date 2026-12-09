package com.templatex.android

enum class TemplateLogLevel { WARNING, ERROR }

object TemplateLogging {
    /** Process-wide logger; null disables. Callback may run concurrently and must not touch UI. */
    @JvmStatic fun setLogCallback(callback: ((TemplateLogLevel, String) -> Unit)?): Boolean =
        TemplateEngine.setLogCallback(callback)
}
