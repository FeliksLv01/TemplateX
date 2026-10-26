import type { GeneratedTextFieldProperties } from '../../catalog/components/textField';

// Like Lynx XInput, the platform control owns the editing buffer and composition.
export class WebTextField {
  private resolved?: string;
  private composing = false;
  private deferred?: string;
  private emitted?: string;
  private echoes: string[] = [];
  constructor(
    private readonly input: HTMLInputElement,
    private readonly onInput: (payload: object) => boolean,
  ) {
    input.type = 'text';
    input.addEventListener('input', this.changed);
    input.addEventListener('compositionstart', this.start);
    input.addEventListener('compositionend', this.end);
  }
  configure(p: GeneratedTextFieldProperties) {
    this.input.disabled = p.disabled;
    this.input.readOnly = p.readOnly;
    this.input.placeholder = p.placeholder;
    this.input.style.fontSize = p.fontSize + 'px';
    this.input.style.fontWeight = String(p.fontWeight);
    this.input.style.color = p.color || '#000000';
    this.input.style.textAlign = p.textAlign;
    this.input.style.letterSpacing = p.letterSpacing + 'px';
    if (p.value === this.resolved) return;
    this.resolved = p.value;
    const echo = this.echoes.indexOf(p.value);
    if (echo >= 0) {
      this.echoes.splice(0, echo + 1);
      if (this.echoes.length || this.composing) return;
    } else this.echoes = [];
    if (this.composing) this.deferred = p.value;
    else this.apply(p.value);
  }
  private apply(value: string) {
    if (this.input.value !== value) {
      const start = this.input.selectionStart,
        end = this.input.selectionEnd;
      this.input.value = value;
      if (document.activeElement === this.input && start !== null && end !== null)
        this.input.setSelectionRange(Math.min(start, value.length), Math.min(end, value.length));
    }
    this.emitted = this.input.value;
  }
  private changed = (event: Event) => {
    if (this.composing || (event as InputEvent).isComposing || this.input.disabled || this.input.readOnly) return;
    const value = this.input.value;
    if (value === this.emitted) return;
    this.emitted = value;
    // Queue before dispatch: a synchronous consumer can acknowledge immediately.
    this.echoes.push(value);
    if (this.echoes.length > 64) this.echoes.shift();
    if (
      !this.onInput({
        value,
        isComposing: false,
        selectionStart: this.input.selectionStart,
        selectionEnd: this.input.selectionEnd,
      })
    )
      this.echoes = [];
  };
  private start = () => {
    this.composing = true;
  };
  private end = () => {
    this.composing = false;
    if (this.deferred !== undefined) {
      const value = this.deferred;
      this.deferred = undefined;
      this.apply(value);
    } else this.changed(new Event('input'));
  };
  dispose() {
    this.input.removeEventListener('input', this.changed);
    this.input.removeEventListener('compositionstart', this.start);
    this.input.removeEventListener('compositionend', this.end);
    this.echoes = [];
    this.deferred = undefined;
  }
}
