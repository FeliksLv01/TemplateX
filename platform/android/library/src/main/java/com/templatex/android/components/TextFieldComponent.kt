package com.templatex.android

import android.content.Context
import android.graphics.Color
import android.graphics.Typeface
import android.os.Build
import android.text.Editable
import android.text.InputFilter
import android.text.TextWatcher
import android.view.Gravity
import android.view.View
import android.view.inputmethod.BaseInputConnection
import android.view.inputmethod.EditorInfo
import android.view.inputmethod.InputConnection
import android.view.inputmethod.InputConnectionWrapper
import android.widget.EditText
import org.json.JSONObject
import kotlin.math.roundToInt

internal class TextFieldComponent(node: RenderNode, border: BorderDrawable, private val density: Float) : Component(node, border) {
    var onInput: ((JSONObject) -> Unit)? = null
    override fun makeView(context: Context, runtime: TemplateEngine, imageLoader: TemplateImageLoader): View =
        SingleLineInput(context).apply { onInput = { this@TextFieldComponent.onInput?.invoke(it) } }

    override fun updateEvent(interaction: NodeInteraction, onAction: ((String) -> Unit)?) {
        super.updateEvent(interaction, onAction)
        view?.let { it.isEnabled = !node.typed.textFieldProperties.disabled; if (!it.isEnabled) it.clearFocus() }
    }

    override fun updateComponent(runtime: TemplateEngine) {
        (view as? SingleLineInput)?.apply {
            onInput = if (node.typed.textFieldProperties.inputAction.isEmpty()) null else { payload -> this@TextFieldComponent.onInput?.invoke(payload) }
            configure(node.typed.textFieldProperties, border.widths(), density)
        }
    }

    override fun release() {
        onInput = null
        (view as? SingleLineInput)?.releaseInput()
        super.release()
    }
}

// LynxUIInput + LynxEditText ownership: native buffer, suppression, and IME lifecycle.
internal class SingleLineInput(context: Context) : EditText(context) {
    var onInput: ((JSONObject) -> Unit)? = null
    private var resolved: String? = null
    private var deferred: String? = null
    private var emitted: String? = null
    private val echoes = mutableListOf<String>()
    private var suppress = false
    private var readOnly = false
    private var released = false
    private val watcher = object : TextWatcher {
        override fun beforeTextChanged(s: CharSequence?, start: Int, count: Int, after: Int) {}
        override fun onTextChanged(s: CharSequence?, start: Int, before: Int, count: Int) {}
        override fun afterTextChanged(s: Editable?) { changed() }
    }

    init {
        isSingleLine = true
        setHorizontallyScrolling(true)
        gravity = Gravity.CENTER_VERTICAL or Gravity.LEFT
        setPadding(0, 0, 0, 0)
        includeFontPadding = false
        minHeight = 0
        minimumHeight = 0
        minWidth = 0
        minimumWidth = 0
        background = null
        imeOptions = EditorInfo.IME_ACTION_DONE
        filters = arrayOf(InputFilter { source, start, end, _, _, _ ->
            if (suppress) null else if (readOnly) "" else {
                val part = source.subSequence(start, end)
                if (part.contains('\n') || part.contains('\r')) part.toString().replace("\n", "").replace("\r", "") else null
            }
        })
        addTextChangedListener(watcher)
    }

    private fun composing() = text?.let { BaseInputConnection.getComposingSpanStart(it) >= 0 } == true

    fun configure(p: GeneratedTextFieldProperties, border: FloatArray, density: Float) {
        readOnly = p.readOnly
        isEnabled = !p.disabled
        isFocusable = !p.disabled && !p.readOnly
        isFocusableInTouchMode = isFocusable
        if (p.disabled || p.readOnly) clearFocus()
        hint = p.placeholder
        setTextSize(android.util.TypedValue.COMPLEX_UNIT_PX, p.fontSize.toFloat() * density)
        val nextTypeface = if (Build.VERSION.SDK_INT >= 28) Typeface.create(Typeface.DEFAULT, p.fontWeight, false)
            else Typeface.create("sans-serif", if (p.fontWeight >= 600) Typeface.BOLD else Typeface.NORMAL)
        if (typeface != nextTypeface) typeface = nextTypeface
        setTextColor(if (p.color.isEmpty()) Color.BLACK else txColor(p.color))
        setHintTextColor(Color.GRAY)
        gravity = Gravity.CENTER_VERTICAL or when (p.textAlign) { TextAlign.CENTER -> Gravity.CENTER_HORIZONTAL; TextAlign.RIGHT -> Gravity.RIGHT; TextAlign.LEFT -> Gravity.LEFT }
        letterSpacing = (p.letterSpacing / p.fontSize).toFloat()
        val padding = (p.padding * density).roundToInt()
        setPadding(padding + border[3].roundToInt(), padding + border[0].roundToInt(), padding + border[1].roundToInt(), padding + border[2].roundToInt())
        if (resolved == p.value) return
        resolved = p.value
        val echo = echoes.indexOf(p.value)
        if (echo >= 0) {
            repeat(echo + 1) { echoes.removeAt(0) }
            if (echoes.isNotEmpty() || composing()) return
        } else echoes.clear()
        if (composing()) deferred = p.value else applyValue(p.value)
    }

    private fun applyValue(value: String) {
        if (text.toString() != value) {
            val start = selectionStart.coerceAtLeast(0)
            val end = selectionEnd.coerceAtLeast(0)
            suppress = true
            try { setText(value); setSelection(start.coerceAtMost(value.length), end.coerceAtMost(value.length)) }
            finally { suppress = false }
        }
        emitted = text.toString()
    }

    private fun changed() {
        if (released || suppress || readOnly || !isEnabled || composing()) return
        deferred?.let { deferred = null; applyValue(it); return }
        val value = text.toString()
        if (value == emitted) return
        emitted = value
        val callback = onInput ?: return
        echoes.add(value)
        if (echoes.size > 64) echoes.removeAt(0)
        callback(JSONObject().put("value", value).put("isComposing", false)
            .put("selectionStart", selectionStart).put("selectionEnd", selectionEnd))
    }

    override fun onCreateInputConnection(outAttrs: EditorInfo): InputConnection? {
        val connection = super.onCreateInputConnection(outAttrs) ?: return null
        return object : InputConnectionWrapper(connection, false) {
            override fun finishComposingText(): Boolean {
                val result = super.finishComposingText()
                changed()
                return result
            }
            override fun commitText(text: CharSequence?, newCursorPosition: Int): Boolean {
                val result = super.commitText(text, newCursorPosition)
                changed()
                return result
            }
        }
    }

    fun releaseInput() {
        released = true
        onInput = null
        removeTextChangedListener(watcher)
        echoes.clear()
        deferred = null
        clearFocus()
    }
}
