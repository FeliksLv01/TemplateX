export const checkBoxColors = new Set(['checkedColor', 'uncheckedBorderColor', 'checkmarkColor', 'disabledFillColor']);
export function validateCheckBoxProperty(type: string, domain: string, name: string, value: unknown) {
  if (domain === 'style' && checkBoxColors.has(name)) {
    if (type !== 'CheckBox') throw Error(`style.${name} is unsupported`);
    if (typeof value !== 'string' || (value !== '' && !/^#(?:[0-9a-f]{6}|[0-9a-f]{8})$/i.test(value)))
      throw Error(`style.${name} must be #RRGGBB or #RRGGBBAA`);
  }
  if (type === 'CheckBox' && domain === 'props' && name === 'shape' && value !== 'circle' && value !== 'square')
    throw Error('props.shape must be circle or square');
}
