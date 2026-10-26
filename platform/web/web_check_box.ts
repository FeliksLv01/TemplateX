import type { GeneratedCheckBoxProperties } from '../../catalog/components/checkBox';

const paths = {
  circle:
    'M 0.70976 0.40104 C 0.72372 0.38675 0.72334 0.36396 0.70892 0.35013 C 0.6945 0.33631 0.67149 0.33668 0.65753 0.35097 L 0.44091 0.57267 L 0.36203 0.49455 C 0.34784 0.48049 0.32482 0.48049 0.31063 0.49455 C 0.29644 0.50861 0.29644 0.5314 0.31063 0.54546 L 0.41563 0.64946 C 0.42252 0.65628 0.43189 0.66008 0.44163 0.66 C 0.45137 0.65992 0.46068 0.65597 0.46745 0.64904 Z ',
  square:
    'M 0.73307 0.39004 C 0.74858 0.37417 0.74816 0.34884 0.73213 0.33348 C 0.71611 0.31812 0.69054 0.31853 0.67503 0.33441 L 0.43434 0.58075 L 0.34671 0.49394 C 0.33093 0.47832 0.30537 0.47832 0.28959 0.49394 C 0.27382 0.50956 0.27382 0.53489 0.28959 0.55051 L 0.40626 0.66607 C 0.41391 0.67365 0.42432 0.67787 0.43515 0.67778 C 0.44597 0.67769 0.45631 0.67331 0.46384 0.6656 Z ',
};
const ns = 'http://www.w3.org/2000/svg';
export class WebCheckBox {
  private svg = document.createElementNS(ns, 'svg');
  private outline = document.createElementNS(ns, 'rect');
  private mark = document.createElementNS(ns, 'path');
  private half = document.createElementNS(ns, 'rect');
  private parameters?: GeneratedCheckBoxProperties;
  constructor(
    private host: HTMLButtonElement,
    private change: (checked: boolean) => void,
  ) {
    host.type = 'button';
    host.setAttribute('role', 'checkbox');
    this.svg.setAttribute('viewBox', '0 0 1 1');
    this.svg.setAttribute('aria-hidden', 'true');
    this.svg.style.cssText =
      'width:20px;height:20px;max-width:100%;max-height:100%;flex-shrink:0;pointer-events:none;stroke:none;stroke-width:0;fill:none';
    this.mark.setAttribute('stroke', 'none');
    this.half.setAttribute('stroke', 'none');
    this.svg.append(this.outline, this.mark, this.half);
    host.appendChild(this.svg);
    host.addEventListener('click', this.activate);
  }
  configure(p: GeneratedCheckBoxProperties) {
    this.parameters = p;
    this.host.disabled = p.disabled;
    this.host.setAttribute('aria-checked', p.indeterminate ? 'mixed' : String(p.checked));
    this.host.setAttribute('aria-label', p.description || 'CheckBox');
    const selected = p.checked || p.indeterminate;
    const square = p.shape === 'square';
    const width = selected ? 0 : square ? 0.08335 : 0.075;
    this.outline.setAttribute('x', String(width / 2));
    this.outline.setAttribute('y', String(width / 2));
    this.outline.setAttribute('width', String(1 - width));
    this.outline.setAttribute('height', String(1 - width));
    this.outline.setAttribute('rx', String((square ? 0.177778 : 0.5) - width / 2));
    this.outline.setAttribute('stroke-width', String(width));
    this.outline.setAttribute('stroke', selected ? 'none' : p.uncheckedBorderColor || '#CCCCCC');
    this.outline.setAttribute(
      'fill',
      selected ? p.checkedColor || '#3077F1' : p.disabled ? p.disabledFillColor || '#F2F2F2' : 'none',
    );
    this.mark.setAttribute('d', square ? paths.square : paths.circle);
    this.mark.setAttribute('fill', p.checkmarkColor || '#FFFFFF');
    this.mark.style.display = p.checked && !p.indeterminate ? '' : 'none';
    const rect = square ? [0.2333, 0.4556, 0.5334, 0.0888] : [0.26, 0.46, 0.48, 0.08];
    ['x', 'y', 'width', 'height'].forEach((key, i) => this.half.setAttribute(key, String(rect[i])));
    this.half.setAttribute('rx', String(rect[3] / 2));
    this.half.setAttribute('fill', p.checkmarkColor || '#FFFFFF');
    this.half.style.display = p.indeterminate ? '' : 'none';
    this.svg.style.opacity = p.disabled && selected ? '.3' : '1';
  }
  private activate = (event: MouseEvent) => {
    event.stopPropagation();
    const p = this.parameters;
    if (p && !p.disabled) this.change(p.indeterminate || !p.checked);
  };
  dispose() {
    this.host.removeEventListener('click', this.activate);
    this.svg.remove();
    this.parameters = undefined;
  }
}
