// Transport framing belongs to the host. TemplateX receives complete A2UI messages only.
export class A2UIJsonlFramer {
  private received = '';
  private pending = '';
  private lines = 0;
  private failed = false;

  pushDelta(fragment: string, onMessage: (message: Record<string, unknown>) => void) {
    if (this.failed) throw new Error('A2UI stream was stopped after an error');
    if (this.received.length + fragment.length > 2 * 1024 * 1024) {
      this.failed = true;
      throw new Error('A2UI stream exceeds 2 MiB');
    }
    this.received += fragment;
    this.pending += fragment;
    this.drain(false, onMessage);
  }

  pushCumulative(text: string, onMessage: (message: Record<string, unknown>) => void) {
    if (!text.startsWith(this.received)) throw new Error('A2UI cumulative prefix changed; start a new generation');
    this.pushDelta(text.slice(this.received.length), onMessage);
  }

  finish(onMessage: (message: Record<string, unknown>) => void) {
    this.drain(true, onMessage);
  }

  reset() {
    this.received = '';
    this.pending = '';
    this.lines = 0;
    this.failed = false;
  }

  private drain(final: boolean, onMessage: (message: Record<string, unknown>) => void) {
    try {
      while (true) {
        const end = this.pending.indexOf('\n');
        if (end < 0 && !final) return;
        if (end < 0 && !this.pending.trim()) {
          this.pending = '';
          return;
        }
        const line = end < 0 ? this.pending : this.pending.slice(0, end);
        this.pending = end < 0 ? '' : this.pending.slice(end + 1);
        if (!line.trim()) {
          if (end < 0) return;
          continue;
        }
        if (line.length > 1024 * 1024 || ++this.lines > 1000) throw new Error('A2UI line budget exceeded');
        const message: unknown = JSON.parse(line);
        if (!message || typeof message !== 'object' || Array.isArray(message))
          throw new Error('A2UI line must be an object');
        onMessage(message as Record<string, unknown>);
        if (end < 0) return;
      }
    } catch (error) {
      this.failed = true;
      throw error;
    }
  }
}
