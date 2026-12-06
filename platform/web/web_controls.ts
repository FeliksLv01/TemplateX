import type { GeneratedSliderProperties } from '../../catalog/components/slider';
import type { GeneratedSwitchProperties } from '../../catalog/components/switch';

export const controlColors = new Set(['onColor', 'offColor', 'thumbColor', 'activeTrackColor', 'inactiveTrackColor']);

export function validateControlProperty(type: string, domain: string, name: string, value: unknown) {
  if (domain === 'style' && controlColors.has(name)) {
    const supported =
      name === 'thumbColor' ? ['Switch', 'Slider'] : ['onColor', 'offColor'].includes(name) ? ['Switch'] : ['Slider'];
    if (!supported.includes(type)) throw Error(`unsupported style.${name}`);
  }
  if ((domain === 'style' && controlColors.has(name)) || (type === 'Divider' && name === 'color')) {
    if (typeof value !== 'string' || !/^#(?:[0-9a-f]{6}|[0-9a-f]{8})$/i.test(value)) throw Error(`invalid ${name}`);
  }
  if (
    type === 'Divider' &&
    (name === 'axis' || name === 'orientation') &&
    value !== 'horizontal' &&
    value !== 'vertical'
  )
    throw Error('invalid divider axis');
  if (type === 'Divider' && name === 'thickness' && (typeof value !== 'number' || value < 0 || value > 10000))
    throw Error('invalid divider thickness');
  if (type === 'Slider' && name === 'step' && (typeof value !== 'number' || value <= 0))
    throw Error('step must be positive');
}

export function configureSwitch(host: HTMLInputElement, p: GeneratedSwitchProperties) {
  host.type = 'checkbox';
  host.setAttribute('role', 'switch');
  host.checked = p.checked;
  host.disabled = p.disabled;
  host.setAttribute('aria-label', p.description || 'Switch');
  host.style.setProperty('--tx-on', p.onColor || '#3077F1');
  host.style.setProperty('--tx-off', p.offColor || '#CCCCCC');
  host.style.setProperty('--tx-thumb', p.thumbColor || '#FFFFFF');
}

export function rangeFill(host: HTMLInputElement) {
  const span = Number(host.max) - Number(host.min);
  host.style.setProperty('--tx-fill', (span > 0 ? ((host.valueAsNumber - Number(host.min)) / span) * 100 : 0) + '%');
}

export function configureSlider(host: HTMLInputElement, p: GeneratedSliderProperties) {
  host.type = 'range';
  host.min = String(p.min);
  host.max = String(Math.max(p.min, p.max));
  host.step = p.step ? String(p.step) : 'any';
  host.value = String(p.value);
  host.disabled = p.disabled;
  host.setAttribute('aria-label', p.description || 'Slider');
  host.style.setProperty('--tx-active', p.activeTrackColor || '#3077F1');
  host.style.setProperty('--tx-inactive', p.inactiveTrackColor || '#CCCCCC');
  host.style.setProperty('--tx-thumb', p.thumbColor || '#FFFFFF');
  rangeFill(host);
}

// Browsers dispatch range "change" for keyboard commits. Pointer tracking
// finishes on release even when the pointer never leaves its initial tick.
export function observeControl(host: HTMLInputElement, slider: boolean, dispatch: (finished: boolean) => void) {
  let pointer: number | null = null;
  let pointerCommit = false;
  const stop = (event: Event) => event.stopPropagation();
  const start = (event: PointerEvent) => {
    if (event.isPrimary && event.button === 0) {
      pointer = event.pointerId;
      pointerCommit = true;
    }
  };
  const finish = (event: PointerEvent) => {
    if (event.pointerId !== pointer) return;
    pointer = null;
    dispatch(true);
  };
  const keyboard = () => {
    pointerCommit = false;
  };
  const input = () => {
    rangeFill(host);
    dispatch(false);
  };
  const change = () => {
    if (!slider || !pointerCommit) dispatch(slider);
  };
  const controller = new AbortController();
  const options = { signal: controller.signal };
  host.addEventListener('click', stop, options);
  host.addEventListener('change', change, options);
  if (slider) {
    host.addEventListener('input', input, options);
    host.addEventListener('pointerdown', start, options);
    host.addEventListener('keydown', keyboard, options);
    window.addEventListener('pointerup', finish, options);
    window.addEventListener('pointercancel', finish, options);
  }
  return () => controller.abort();
}
