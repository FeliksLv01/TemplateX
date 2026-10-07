import {
  parseCornerRadius,
  parseCornerRadii,
  parseEdgeNumbers,
  parseEdgeStrings,
  parseOptionalNumber,
  parseOptionalString,
  parseShadowLayers,
  type CornerRadius,
  type ShadowLayer,
} from './appearance_values';

export type GeneratedUpdate = 'none' | 'component' | 'appearance' | 'interaction' | 'componentAndAppearance';
export interface GeneratedViewProperties {
  padding: number;
  gap: number;
  overflow: string;
  backgroundColor: string;
  borderRadius: CornerRadius[] | null;
  borderTopLeftRadius: CornerRadius | null;
  borderTopRightRadius: CornerRadius | null;
  borderBottomRightRadius: CornerRadius | null;
  borderBottomLeftRadius: CornerRadius | null;
  borderWidth: number[] | null;
  borderTopWidth: number | null;
  borderRightWidth: number | null;
  borderBottomWidth: number | null;
  borderLeftWidth: number | null;
  borderColor: string[] | null;
  borderTopColor: string | null;
  borderRightColor: string | null;
  borderBottomColor: string | null;
  borderLeftColor: string | null;
  borderStyle: string[] | null;
  borderTopStyle: string | null;
  borderRightStyle: string | null;
  borderBottomStyle: string | null;
  borderLeftStyle: string | null;
  boxShadow: ShadowLayer[] | null;
}
export interface GeneratedRowProperties {
  padding: number;
  gap: number;
  overflow: string;
  backgroundColor: string;
  borderRadius: CornerRadius[] | null;
  borderTopLeftRadius: CornerRadius | null;
  borderTopRightRadius: CornerRadius | null;
  borderBottomRightRadius: CornerRadius | null;
  borderBottomLeftRadius: CornerRadius | null;
  borderWidth: number[] | null;
  borderTopWidth: number | null;
  borderRightWidth: number | null;
  borderBottomWidth: number | null;
  borderLeftWidth: number | null;
  borderColor: string[] | null;
  borderTopColor: string | null;
  borderRightColor: string | null;
  borderBottomColor: string | null;
  borderLeftColor: string | null;
  borderStyle: string[] | null;
  borderTopStyle: string | null;
  borderRightStyle: string | null;
  borderBottomStyle: string | null;
  borderLeftStyle: string | null;
  boxShadow: ShadowLayer[] | null;
}
export interface GeneratedColumnProperties {
  padding: number;
  gap: number;
  overflow: string;
  backgroundColor: string;
  borderRadius: CornerRadius[] | null;
  borderTopLeftRadius: CornerRadius | null;
  borderTopRightRadius: CornerRadius | null;
  borderBottomRightRadius: CornerRadius | null;
  borderBottomLeftRadius: CornerRadius | null;
  borderWidth: number[] | null;
  borderTopWidth: number | null;
  borderRightWidth: number | null;
  borderBottomWidth: number | null;
  borderLeftWidth: number | null;
  borderColor: string[] | null;
  borderTopColor: string | null;
  borderRightColor: string | null;
  borderBottomColor: string | null;
  borderLeftColor: string | null;
  borderStyle: string[] | null;
  borderTopStyle: string | null;
  borderRightStyle: string | null;
  borderBottomStyle: string | null;
  borderLeftStyle: string | null;
  boxShadow: ShadowLayer[] | null;
}
export interface GeneratedTextProperties {
  padding: number;
  gap: number;
  overflow: string;
  backgroundColor: string;
  borderRadius: CornerRadius[] | null;
  borderTopLeftRadius: CornerRadius | null;
  borderTopRightRadius: CornerRadius | null;
  borderBottomRightRadius: CornerRadius | null;
  borderBottomLeftRadius: CornerRadius | null;
  borderWidth: number[] | null;
  borderTopWidth: number | null;
  borderRightWidth: number | null;
  borderBottomWidth: number | null;
  borderLeftWidth: number | null;
  borderColor: string[] | null;
  borderTopColor: string | null;
  borderRightColor: string | null;
  borderBottomColor: string | null;
  borderLeftColor: string | null;
  borderStyle: string[] | null;
  borderTopStyle: string | null;
  borderRightStyle: string | null;
  borderBottomStyle: string | null;
  borderLeftStyle: string | null;
  boxShadow: ShadowLayer[] | null;
  text: string;
  fontSize: number;
  fontWeight: number;
  maxLines: number;
  textAlign: string;
  lineHeight: number;
  letterSpacing: number;
  color: string;
}
export interface GeneratedButtonProperties {
  padding: number;
  gap: number;
  overflow: string;
  backgroundColor: string;
  borderRadius: CornerRadius[] | null;
  borderTopLeftRadius: CornerRadius | null;
  borderTopRightRadius: CornerRadius | null;
  borderBottomRightRadius: CornerRadius | null;
  borderBottomLeftRadius: CornerRadius | null;
  borderWidth: number[] | null;
  borderTopWidth: number | null;
  borderRightWidth: number | null;
  borderBottomWidth: number | null;
  borderLeftWidth: number | null;
  borderColor: string[] | null;
  borderTopColor: string | null;
  borderRightColor: string | null;
  borderBottomColor: string | null;
  borderLeftColor: string | null;
  borderStyle: string[] | null;
  borderTopStyle: string | null;
  borderRightStyle: string | null;
  borderBottomStyle: string | null;
  borderLeftStyle: string | null;
  boxShadow: ShadowLayer[] | null;
  text: string;
  fontSize: number;
  fontWeight: number;
  maxLines: number;
  disabled: boolean;
}
export interface GeneratedImageProperties {
  padding: number;
  gap: number;
  overflow: string;
  backgroundColor: string;
  borderRadius: CornerRadius[] | null;
  borderTopLeftRadius: CornerRadius | null;
  borderTopRightRadius: CornerRadius | null;
  borderBottomRightRadius: CornerRadius | null;
  borderBottomLeftRadius: CornerRadius | null;
  borderWidth: number[] | null;
  borderTopWidth: number | null;
  borderRightWidth: number | null;
  borderBottomWidth: number | null;
  borderLeftWidth: number | null;
  borderColor: string[] | null;
  borderTopColor: string | null;
  borderRightColor: string | null;
  borderBottomColor: string | null;
  borderLeftColor: string | null;
  borderStyle: string[] | null;
  borderTopStyle: string | null;
  borderRightStyle: string | null;
  borderBottomStyle: string | null;
  borderLeftStyle: string | null;
  boxShadow: ShadowLayer[] | null;
  url: string;
  placeholder: string;
  description: string;
  fit: string;
  loadAction: string;
  errorAction: string;
}
export interface GeneratedCardProperties {
  padding: number;
  gap: number;
  overflow: string;
  backgroundColor: string;
  borderRadius: CornerRadius[] | null;
  borderTopLeftRadius: CornerRadius | null;
  borderTopRightRadius: CornerRadius | null;
  borderBottomRightRadius: CornerRadius | null;
  borderBottomLeftRadius: CornerRadius | null;
  borderWidth: number[] | null;
  borderTopWidth: number | null;
  borderRightWidth: number | null;
  borderBottomWidth: number | null;
  borderLeftWidth: number | null;
  borderColor: string[] | null;
  borderTopColor: string | null;
  borderRightColor: string | null;
  borderBottomColor: string | null;
  borderLeftColor: string | null;
  borderStyle: string[] | null;
  borderTopStyle: string | null;
  borderRightStyle: string | null;
  borderBottomStyle: string | null;
  borderLeftStyle: string | null;
  boxShadow: ShadowLayer[] | null;
}
export interface GeneratedListProperties {
  padding: number;
  gap: number;
  overflow: string;
  backgroundColor: string;
  borderRadius: CornerRadius[] | null;
  borderTopLeftRadius: CornerRadius | null;
  borderTopRightRadius: CornerRadius | null;
  borderBottomRightRadius: CornerRadius | null;
  borderBottomLeftRadius: CornerRadius | null;
  borderWidth: number[] | null;
  borderTopWidth: number | null;
  borderRightWidth: number | null;
  borderBottomWidth: number | null;
  borderLeftWidth: number | null;
  borderColor: string[] | null;
  borderTopColor: string | null;
  borderRightColor: string | null;
  borderBottomColor: string | null;
  borderLeftColor: string | null;
  borderStyle: string[] | null;
  borderTopStyle: string | null;
  borderRightStyle: string | null;
  borderBottomStyle: string | null;
  borderLeftStyle: string | null;
  boxShadow: ShadowLayer[] | null;
  orientation: string;
}
export interface GeneratedScrollProperties {
  padding: number;
  gap: number;
  overflow: string;
  backgroundColor: string;
  borderRadius: CornerRadius[] | null;
  borderTopLeftRadius: CornerRadius | null;
  borderTopRightRadius: CornerRadius | null;
  borderBottomRightRadius: CornerRadius | null;
  borderBottomLeftRadius: CornerRadius | null;
  borderWidth: number[] | null;
  borderTopWidth: number | null;
  borderRightWidth: number | null;
  borderBottomWidth: number | null;
  borderLeftWidth: number | null;
  borderColor: string[] | null;
  borderTopColor: string | null;
  borderRightColor: string | null;
  borderBottomColor: string | null;
  borderLeftColor: string | null;
  borderStyle: string[] | null;
  borderTopStyle: string | null;
  borderRightStyle: string | null;
  borderBottomStyle: string | null;
  borderLeftStyle: string | null;
  boxShadow: ShadowLayer[] | null;
  orientation: string;
}
export interface GeneratedCatalogBadgeProperties {
  padding: number;
  gap: number;
  overflow: string;
  backgroundColor: string;
  borderRadius: CornerRadius[] | null;
  borderTopLeftRadius: CornerRadius | null;
  borderTopRightRadius: CornerRadius | null;
  borderBottomRightRadius: CornerRadius | null;
  borderBottomLeftRadius: CornerRadius | null;
  borderWidth: number[] | null;
  borderTopWidth: number | null;
  borderRightWidth: number | null;
  borderBottomWidth: number | null;
  borderLeftWidth: number | null;
  borderColor: string[] | null;
  borderTopColor: string | null;
  borderRightColor: string | null;
  borderBottomColor: string | null;
  borderLeftColor: string | null;
  borderStyle: string[] | null;
  borderTopStyle: string | null;
  borderRightStyle: string | null;
  borderBottomStyle: string | null;
  borderLeftStyle: string | null;
  boxShadow: ShadowLayer[] | null;
  label: string;
}
export interface GeneratedCatalogContainerProperties {
  padding: number;
  gap: number;
  overflow: string;
  backgroundColor: string;
  borderRadius: CornerRadius[] | null;
  borderTopLeftRadius: CornerRadius | null;
  borderTopRightRadius: CornerRadius | null;
  borderBottomRightRadius: CornerRadius | null;
  borderBottomLeftRadius: CornerRadius | null;
  borderWidth: number[] | null;
  borderTopWidth: number | null;
  borderRightWidth: number | null;
  borderBottomWidth: number | null;
  borderLeftWidth: number | null;
  borderColor: string[] | null;
  borderTopColor: string | null;
  borderRightColor: string | null;
  borderBottomColor: string | null;
  borderLeftColor: string | null;
  borderStyle: string[] | null;
  borderTopStyle: string | null;
  borderRightStyle: string | null;
  borderBottomStyle: string | null;
  borderLeftStyle: string | null;
  boxShadow: ShadowLayer[] | null;
}
export interface GeneratedNodeProperties {
  padding: number;
  gap: number;
  overflow: string;
  backgroundColor: string;
  borderRadius: CornerRadius[] | null;
  borderTopLeftRadius: CornerRadius | null;
  borderTopRightRadius: CornerRadius | null;
  borderBottomRightRadius: CornerRadius | null;
  borderBottomLeftRadius: CornerRadius | null;
  borderWidth: number[] | null;
  borderTopWidth: number | null;
  borderRightWidth: number | null;
  borderBottomWidth: number | null;
  borderLeftWidth: number | null;
  borderColor: string[] | null;
  borderTopColor: string | null;
  borderRightColor: string | null;
  borderBottomColor: string | null;
  borderLeftColor: string | null;
  borderStyle: string[] | null;
  borderTopStyle: string | null;
  borderRightStyle: string | null;
  borderBottomStyle: string | null;
  borderLeftStyle: string | null;
  boxShadow: ShadowLayer[] | null;
  text: string;
  fontSize: number;
  fontWeight: number;
  maxLines: number;
  textAlign: string;
  lineHeight: number;
  letterSpacing: number;
  color: string;
  disabled: boolean;
  url: string;
  placeholder: string;
  description: string;
  fit: string;
  loadAction: string;
  errorAction: string;
  orientation: string;
  label: string;
}
export function selectViewProperties(current: GeneratedNodeProperties): GeneratedViewProperties {
  return {
    padding: current.padding,
    gap: current.gap,
    overflow: current.overflow,
    backgroundColor: current.backgroundColor,
    borderRadius: current.borderRadius,
    borderTopLeftRadius: current.borderTopLeftRadius,
    borderTopRightRadius: current.borderTopRightRadius,
    borderBottomRightRadius: current.borderBottomRightRadius,
    borderBottomLeftRadius: current.borderBottomLeftRadius,
    borderWidth: current.borderWidth,
    borderTopWidth: current.borderTopWidth,
    borderRightWidth: current.borderRightWidth,
    borderBottomWidth: current.borderBottomWidth,
    borderLeftWidth: current.borderLeftWidth,
    borderColor: current.borderColor,
    borderTopColor: current.borderTopColor,
    borderRightColor: current.borderRightColor,
    borderBottomColor: current.borderBottomColor,
    borderLeftColor: current.borderLeftColor,
    borderStyle: current.borderStyle,
    borderTopStyle: current.borderTopStyle,
    borderRightStyle: current.borderRightStyle,
    borderBottomStyle: current.borderBottomStyle,
    borderLeftStyle: current.borderLeftStyle,
    boxShadow: current.boxShadow,
  };
}
export function selectRowProperties(current: GeneratedNodeProperties): GeneratedRowProperties {
  return {
    padding: current.padding,
    gap: current.gap,
    overflow: current.overflow,
    backgroundColor: current.backgroundColor,
    borderRadius: current.borderRadius,
    borderTopLeftRadius: current.borderTopLeftRadius,
    borderTopRightRadius: current.borderTopRightRadius,
    borderBottomRightRadius: current.borderBottomRightRadius,
    borderBottomLeftRadius: current.borderBottomLeftRadius,
    borderWidth: current.borderWidth,
    borderTopWidth: current.borderTopWidth,
    borderRightWidth: current.borderRightWidth,
    borderBottomWidth: current.borderBottomWidth,
    borderLeftWidth: current.borderLeftWidth,
    borderColor: current.borderColor,
    borderTopColor: current.borderTopColor,
    borderRightColor: current.borderRightColor,
    borderBottomColor: current.borderBottomColor,
    borderLeftColor: current.borderLeftColor,
    borderStyle: current.borderStyle,
    borderTopStyle: current.borderTopStyle,
    borderRightStyle: current.borderRightStyle,
    borderBottomStyle: current.borderBottomStyle,
    borderLeftStyle: current.borderLeftStyle,
    boxShadow: current.boxShadow,
  };
}
export function selectColumnProperties(current: GeneratedNodeProperties): GeneratedColumnProperties {
  return {
    padding: current.padding,
    gap: current.gap,
    overflow: current.overflow,
    backgroundColor: current.backgroundColor,
    borderRadius: current.borderRadius,
    borderTopLeftRadius: current.borderTopLeftRadius,
    borderTopRightRadius: current.borderTopRightRadius,
    borderBottomRightRadius: current.borderBottomRightRadius,
    borderBottomLeftRadius: current.borderBottomLeftRadius,
    borderWidth: current.borderWidth,
    borderTopWidth: current.borderTopWidth,
    borderRightWidth: current.borderRightWidth,
    borderBottomWidth: current.borderBottomWidth,
    borderLeftWidth: current.borderLeftWidth,
    borderColor: current.borderColor,
    borderTopColor: current.borderTopColor,
    borderRightColor: current.borderRightColor,
    borderBottomColor: current.borderBottomColor,
    borderLeftColor: current.borderLeftColor,
    borderStyle: current.borderStyle,
    borderTopStyle: current.borderTopStyle,
    borderRightStyle: current.borderRightStyle,
    borderBottomStyle: current.borderBottomStyle,
    borderLeftStyle: current.borderLeftStyle,
    boxShadow: current.boxShadow,
  };
}
export function selectTextProperties(current: GeneratedNodeProperties): GeneratedTextProperties {
  return {
    padding: current.padding,
    gap: current.gap,
    overflow: current.overflow,
    backgroundColor: current.backgroundColor,
    borderRadius: current.borderRadius,
    borderTopLeftRadius: current.borderTopLeftRadius,
    borderTopRightRadius: current.borderTopRightRadius,
    borderBottomRightRadius: current.borderBottomRightRadius,
    borderBottomLeftRadius: current.borderBottomLeftRadius,
    borderWidth: current.borderWidth,
    borderTopWidth: current.borderTopWidth,
    borderRightWidth: current.borderRightWidth,
    borderBottomWidth: current.borderBottomWidth,
    borderLeftWidth: current.borderLeftWidth,
    borderColor: current.borderColor,
    borderTopColor: current.borderTopColor,
    borderRightColor: current.borderRightColor,
    borderBottomColor: current.borderBottomColor,
    borderLeftColor: current.borderLeftColor,
    borderStyle: current.borderStyle,
    borderTopStyle: current.borderTopStyle,
    borderRightStyle: current.borderRightStyle,
    borderBottomStyle: current.borderBottomStyle,
    borderLeftStyle: current.borderLeftStyle,
    boxShadow: current.boxShadow,
    text: current.text,
    fontSize: current.fontSize,
    fontWeight: current.fontWeight,
    maxLines: current.maxLines,
    textAlign: current.textAlign,
    lineHeight: current.lineHeight,
    letterSpacing: current.letterSpacing,
    color: current.color,
  };
}
export function selectButtonProperties(current: GeneratedNodeProperties): GeneratedButtonProperties {
  return {
    padding: current.padding,
    gap: current.gap,
    overflow: current.overflow,
    backgroundColor: current.backgroundColor,
    borderRadius: current.borderRadius,
    borderTopLeftRadius: current.borderTopLeftRadius,
    borderTopRightRadius: current.borderTopRightRadius,
    borderBottomRightRadius: current.borderBottomRightRadius,
    borderBottomLeftRadius: current.borderBottomLeftRadius,
    borderWidth: current.borderWidth,
    borderTopWidth: current.borderTopWidth,
    borderRightWidth: current.borderRightWidth,
    borderBottomWidth: current.borderBottomWidth,
    borderLeftWidth: current.borderLeftWidth,
    borderColor: current.borderColor,
    borderTopColor: current.borderTopColor,
    borderRightColor: current.borderRightColor,
    borderBottomColor: current.borderBottomColor,
    borderLeftColor: current.borderLeftColor,
    borderStyle: current.borderStyle,
    borderTopStyle: current.borderTopStyle,
    borderRightStyle: current.borderRightStyle,
    borderBottomStyle: current.borderBottomStyle,
    borderLeftStyle: current.borderLeftStyle,
    boxShadow: current.boxShadow,
    text: current.text,
    fontSize: current.fontSize,
    fontWeight: current.fontWeight,
    maxLines: current.maxLines,
    disabled: current.disabled,
  };
}
export function selectImageProperties(current: GeneratedNodeProperties): GeneratedImageProperties {
  return {
    padding: current.padding,
    gap: current.gap,
    overflow: current.overflow,
    backgroundColor: current.backgroundColor,
    borderRadius: current.borderRadius,
    borderTopLeftRadius: current.borderTopLeftRadius,
    borderTopRightRadius: current.borderTopRightRadius,
    borderBottomRightRadius: current.borderBottomRightRadius,
    borderBottomLeftRadius: current.borderBottomLeftRadius,
    borderWidth: current.borderWidth,
    borderTopWidth: current.borderTopWidth,
    borderRightWidth: current.borderRightWidth,
    borderBottomWidth: current.borderBottomWidth,
    borderLeftWidth: current.borderLeftWidth,
    borderColor: current.borderColor,
    borderTopColor: current.borderTopColor,
    borderRightColor: current.borderRightColor,
    borderBottomColor: current.borderBottomColor,
    borderLeftColor: current.borderLeftColor,
    borderStyle: current.borderStyle,
    borderTopStyle: current.borderTopStyle,
    borderRightStyle: current.borderRightStyle,
    borderBottomStyle: current.borderBottomStyle,
    borderLeftStyle: current.borderLeftStyle,
    boxShadow: current.boxShadow,
    url: current.url,
    placeholder: current.placeholder,
    description: current.description,
    fit: current.fit,
    loadAction: current.loadAction,
    errorAction: current.errorAction,
  };
}
export function selectCardProperties(current: GeneratedNodeProperties): GeneratedCardProperties {
  return {
    padding: current.padding,
    gap: current.gap,
    overflow: current.overflow,
    backgroundColor: current.backgroundColor,
    borderRadius: current.borderRadius,
    borderTopLeftRadius: current.borderTopLeftRadius,
    borderTopRightRadius: current.borderTopRightRadius,
    borderBottomRightRadius: current.borderBottomRightRadius,
    borderBottomLeftRadius: current.borderBottomLeftRadius,
    borderWidth: current.borderWidth,
    borderTopWidth: current.borderTopWidth,
    borderRightWidth: current.borderRightWidth,
    borderBottomWidth: current.borderBottomWidth,
    borderLeftWidth: current.borderLeftWidth,
    borderColor: current.borderColor,
    borderTopColor: current.borderTopColor,
    borderRightColor: current.borderRightColor,
    borderBottomColor: current.borderBottomColor,
    borderLeftColor: current.borderLeftColor,
    borderStyle: current.borderStyle,
    borderTopStyle: current.borderTopStyle,
    borderRightStyle: current.borderRightStyle,
    borderBottomStyle: current.borderBottomStyle,
    borderLeftStyle: current.borderLeftStyle,
    boxShadow: current.boxShadow,
  };
}
export function selectListProperties(current: GeneratedNodeProperties): GeneratedListProperties {
  return {
    padding: current.padding,
    gap: current.gap,
    overflow: current.overflow,
    backgroundColor: current.backgroundColor,
    borderRadius: current.borderRadius,
    borderTopLeftRadius: current.borderTopLeftRadius,
    borderTopRightRadius: current.borderTopRightRadius,
    borderBottomRightRadius: current.borderBottomRightRadius,
    borderBottomLeftRadius: current.borderBottomLeftRadius,
    borderWidth: current.borderWidth,
    borderTopWidth: current.borderTopWidth,
    borderRightWidth: current.borderRightWidth,
    borderBottomWidth: current.borderBottomWidth,
    borderLeftWidth: current.borderLeftWidth,
    borderColor: current.borderColor,
    borderTopColor: current.borderTopColor,
    borderRightColor: current.borderRightColor,
    borderBottomColor: current.borderBottomColor,
    borderLeftColor: current.borderLeftColor,
    borderStyle: current.borderStyle,
    borderTopStyle: current.borderTopStyle,
    borderRightStyle: current.borderRightStyle,
    borderBottomStyle: current.borderBottomStyle,
    borderLeftStyle: current.borderLeftStyle,
    boxShadow: current.boxShadow,
    orientation: current.orientation,
  };
}
export function selectScrollProperties(current: GeneratedNodeProperties): GeneratedScrollProperties {
  return {
    padding: current.padding,
    gap: current.gap,
    overflow: current.overflow,
    backgroundColor: current.backgroundColor,
    borderRadius: current.borderRadius,
    borderTopLeftRadius: current.borderTopLeftRadius,
    borderTopRightRadius: current.borderTopRightRadius,
    borderBottomRightRadius: current.borderBottomRightRadius,
    borderBottomLeftRadius: current.borderBottomLeftRadius,
    borderWidth: current.borderWidth,
    borderTopWidth: current.borderTopWidth,
    borderRightWidth: current.borderRightWidth,
    borderBottomWidth: current.borderBottomWidth,
    borderLeftWidth: current.borderLeftWidth,
    borderColor: current.borderColor,
    borderTopColor: current.borderTopColor,
    borderRightColor: current.borderRightColor,
    borderBottomColor: current.borderBottomColor,
    borderLeftColor: current.borderLeftColor,
    borderStyle: current.borderStyle,
    borderTopStyle: current.borderTopStyle,
    borderRightStyle: current.borderRightStyle,
    borderBottomStyle: current.borderBottomStyle,
    borderLeftStyle: current.borderLeftStyle,
    boxShadow: current.boxShadow,
    orientation: current.orientation,
  };
}
export function selectCatalogBadgeProperties(current: GeneratedNodeProperties): GeneratedCatalogBadgeProperties {
  return {
    padding: current.padding,
    gap: current.gap,
    overflow: current.overflow,
    backgroundColor: current.backgroundColor,
    borderRadius: current.borderRadius,
    borderTopLeftRadius: current.borderTopLeftRadius,
    borderTopRightRadius: current.borderTopRightRadius,
    borderBottomRightRadius: current.borderBottomRightRadius,
    borderBottomLeftRadius: current.borderBottomLeftRadius,
    borderWidth: current.borderWidth,
    borderTopWidth: current.borderTopWidth,
    borderRightWidth: current.borderRightWidth,
    borderBottomWidth: current.borderBottomWidth,
    borderLeftWidth: current.borderLeftWidth,
    borderColor: current.borderColor,
    borderTopColor: current.borderTopColor,
    borderRightColor: current.borderRightColor,
    borderBottomColor: current.borderBottomColor,
    borderLeftColor: current.borderLeftColor,
    borderStyle: current.borderStyle,
    borderTopStyle: current.borderTopStyle,
    borderRightStyle: current.borderRightStyle,
    borderBottomStyle: current.borderBottomStyle,
    borderLeftStyle: current.borderLeftStyle,
    boxShadow: current.boxShadow,
    label: current.label,
  };
}
export function selectCatalogContainerProperties(
  current: GeneratedNodeProperties,
): GeneratedCatalogContainerProperties {
  return {
    padding: current.padding,
    gap: current.gap,
    overflow: current.overflow,
    backgroundColor: current.backgroundColor,
    borderRadius: current.borderRadius,
    borderTopLeftRadius: current.borderTopLeftRadius,
    borderTopRightRadius: current.borderTopRightRadius,
    borderBottomRightRadius: current.borderBottomRightRadius,
    borderBottomLeftRadius: current.borderBottomLeftRadius,
    borderWidth: current.borderWidth,
    borderTopWidth: current.borderTopWidth,
    borderRightWidth: current.borderRightWidth,
    borderBottomWidth: current.borderBottomWidth,
    borderLeftWidth: current.borderLeftWidth,
    borderColor: current.borderColor,
    borderTopColor: current.borderTopColor,
    borderRightColor: current.borderRightColor,
    borderBottomColor: current.borderBottomColor,
    borderLeftColor: current.borderLeftColor,
    borderStyle: current.borderStyle,
    borderTopStyle: current.borderTopStyle,
    borderRightStyle: current.borderRightStyle,
    borderBottomStyle: current.borderBottomStyle,
    borderLeftStyle: current.borderLeftStyle,
    boxShadow: current.boxShadow,
  };
}
export function createGeneratedNodeProperties(): GeneratedNodeProperties {
  return {
    padding: 0,
    gap: 0,
    overflow: 'hidden',
    backgroundColor: '',
    borderRadius: null,
    borderTopLeftRadius: null,
    borderTopRightRadius: null,
    borderBottomRightRadius: null,
    borderBottomLeftRadius: null,
    borderWidth: null,
    borderTopWidth: null,
    borderRightWidth: null,
    borderBottomWidth: null,
    borderLeftWidth: null,
    borderColor: null,
    borderTopColor: null,
    borderRightColor: null,
    borderBottomColor: null,
    borderLeftColor: null,
    borderStyle: null,
    borderTopStyle: null,
    borderRightStyle: null,
    borderBottomStyle: null,
    borderLeftStyle: null,
    boxShadow: null,
    text: '',
    fontSize: 15,
    fontWeight: 400,
    maxLines: 0,
    textAlign: 'left',
    lineHeight: 0,
    letterSpacing: 0,
    color: '',
    disabled: false,
    url: '',
    placeholder: '',
    description: '',
    fit: 'fill',
    loadAction: '',
    errorAction: '',
    orientation: 'vertical',
    label: '',
  };
}
export function supportsGeneratedNodeProperty(component: string, domain: 'props' | 'style', name: string): boolean {
  switch (`${domain}:${name}`) {
    case 'style:padding':
      return [
        'View',
        'Row',
        'Column',
        'Text',
        'Button',
        'Image',
        'Card',
        'List',
        'Scroll',
        'CatalogBadge',
        'CatalogContainer',
      ].includes(component);
    case 'style:gap':
      return [
        'View',
        'Row',
        'Column',
        'Text',
        'Button',
        'Image',
        'Card',
        'List',
        'Scroll',
        'CatalogBadge',
        'CatalogContainer',
      ].includes(component);
    case 'style:overflow':
      return [
        'View',
        'Row',
        'Column',
        'Text',
        'Button',
        'Image',
        'Card',
        'List',
        'Scroll',
        'CatalogBadge',
        'CatalogContainer',
      ].includes(component);
    case 'style:backgroundColor':
      return [
        'View',
        'Row',
        'Column',
        'Text',
        'Button',
        'Image',
        'Card',
        'List',
        'Scroll',
        'CatalogBadge',
        'CatalogContainer',
      ].includes(component);
    case 'style:borderRadius':
      return [
        'View',
        'Row',
        'Column',
        'Text',
        'Button',
        'Image',
        'Card',
        'List',
        'Scroll',
        'CatalogBadge',
        'CatalogContainer',
      ].includes(component);
    case 'style:borderTopLeftRadius':
      return [
        'View',
        'Row',
        'Column',
        'Text',
        'Button',
        'Image',
        'Card',
        'List',
        'Scroll',
        'CatalogBadge',
        'CatalogContainer',
      ].includes(component);
    case 'style:borderTopRightRadius':
      return [
        'View',
        'Row',
        'Column',
        'Text',
        'Button',
        'Image',
        'Card',
        'List',
        'Scroll',
        'CatalogBadge',
        'CatalogContainer',
      ].includes(component);
    case 'style:borderBottomRightRadius':
      return [
        'View',
        'Row',
        'Column',
        'Text',
        'Button',
        'Image',
        'Card',
        'List',
        'Scroll',
        'CatalogBadge',
        'CatalogContainer',
      ].includes(component);
    case 'style:borderBottomLeftRadius':
      return [
        'View',
        'Row',
        'Column',
        'Text',
        'Button',
        'Image',
        'Card',
        'List',
        'Scroll',
        'CatalogBadge',
        'CatalogContainer',
      ].includes(component);
    case 'style:borderWidth':
      return [
        'View',
        'Row',
        'Column',
        'Text',
        'Button',
        'Image',
        'Card',
        'List',
        'Scroll',
        'CatalogBadge',
        'CatalogContainer',
      ].includes(component);
    case 'style:borderTopWidth':
      return [
        'View',
        'Row',
        'Column',
        'Text',
        'Button',
        'Image',
        'Card',
        'List',
        'Scroll',
        'CatalogBadge',
        'CatalogContainer',
      ].includes(component);
    case 'style:borderRightWidth':
      return [
        'View',
        'Row',
        'Column',
        'Text',
        'Button',
        'Image',
        'Card',
        'List',
        'Scroll',
        'CatalogBadge',
        'CatalogContainer',
      ].includes(component);
    case 'style:borderBottomWidth':
      return [
        'View',
        'Row',
        'Column',
        'Text',
        'Button',
        'Image',
        'Card',
        'List',
        'Scroll',
        'CatalogBadge',
        'CatalogContainer',
      ].includes(component);
    case 'style:borderLeftWidth':
      return [
        'View',
        'Row',
        'Column',
        'Text',
        'Button',
        'Image',
        'Card',
        'List',
        'Scroll',
        'CatalogBadge',
        'CatalogContainer',
      ].includes(component);
    case 'style:borderColor':
      return [
        'View',
        'Row',
        'Column',
        'Text',
        'Button',
        'Image',
        'Card',
        'List',
        'Scroll',
        'CatalogBadge',
        'CatalogContainer',
      ].includes(component);
    case 'style:borderTopColor':
      return [
        'View',
        'Row',
        'Column',
        'Text',
        'Button',
        'Image',
        'Card',
        'List',
        'Scroll',
        'CatalogBadge',
        'CatalogContainer',
      ].includes(component);
    case 'style:borderRightColor':
      return [
        'View',
        'Row',
        'Column',
        'Text',
        'Button',
        'Image',
        'Card',
        'List',
        'Scroll',
        'CatalogBadge',
        'CatalogContainer',
      ].includes(component);
    case 'style:borderBottomColor':
      return [
        'View',
        'Row',
        'Column',
        'Text',
        'Button',
        'Image',
        'Card',
        'List',
        'Scroll',
        'CatalogBadge',
        'CatalogContainer',
      ].includes(component);
    case 'style:borderLeftColor':
      return [
        'View',
        'Row',
        'Column',
        'Text',
        'Button',
        'Image',
        'Card',
        'List',
        'Scroll',
        'CatalogBadge',
        'CatalogContainer',
      ].includes(component);
    case 'style:borderStyle':
      return [
        'View',
        'Row',
        'Column',
        'Text',
        'Button',
        'Image',
        'Card',
        'List',
        'Scroll',
        'CatalogBadge',
        'CatalogContainer',
      ].includes(component);
    case 'style:borderTopStyle':
      return [
        'View',
        'Row',
        'Column',
        'Text',
        'Button',
        'Image',
        'Card',
        'List',
        'Scroll',
        'CatalogBadge',
        'CatalogContainer',
      ].includes(component);
    case 'style:borderRightStyle':
      return [
        'View',
        'Row',
        'Column',
        'Text',
        'Button',
        'Image',
        'Card',
        'List',
        'Scroll',
        'CatalogBadge',
        'CatalogContainer',
      ].includes(component);
    case 'style:borderBottomStyle':
      return [
        'View',
        'Row',
        'Column',
        'Text',
        'Button',
        'Image',
        'Card',
        'List',
        'Scroll',
        'CatalogBadge',
        'CatalogContainer',
      ].includes(component);
    case 'style:borderLeftStyle':
      return [
        'View',
        'Row',
        'Column',
        'Text',
        'Button',
        'Image',
        'Card',
        'List',
        'Scroll',
        'CatalogBadge',
        'CatalogContainer',
      ].includes(component);
    case 'style:boxShadow':
      return [
        'View',
        'Row',
        'Column',
        'Text',
        'Button',
        'Image',
        'Card',
        'List',
        'Scroll',
        'CatalogBadge',
        'CatalogContainer',
      ].includes(component);
    case 'props:text':
      return ['Text', 'Button'].includes(component);
    case 'style:fontSize':
      return ['Text', 'Button'].includes(component);
    case 'style:fontWeight':
      return ['Text', 'Button'].includes(component);
    case 'style:maxLines':
      return ['Text', 'Button'].includes(component);
    case 'style:textAlign':
      return ['Text'].includes(component);
    case 'style:lineHeight':
      return ['Text'].includes(component);
    case 'style:letterSpacing':
      return ['Text'].includes(component);
    case 'style:color':
      return ['Text'].includes(component);
    case 'props:disabled':
      return ['Button'].includes(component);
    case 'props:url':
      return ['Image'].includes(component);
    case 'props:placeholder':
      return ['Image'].includes(component);
    case 'props:description':
      return ['Image'].includes(component);
    case 'props:fit':
      return ['Image'].includes(component);
    case 'props:loadAction':
      return ['Image'].includes(component);
    case 'props:errorAction':
      return ['Image'].includes(component);
    case 'props:orientation':
      return ['List', 'Scroll'].includes(component);
    case 'props:items':
      return ['List'].includes(component);
    case 'props:label':
      return ['CatalogBadge'].includes(component);
    default:
      return false;
  }
}
export function generatedNodePropertyType(component: string, domain: 'props' | 'style', name: string): string | null {
  if (!supportsGeneratedNodeProperty(component, domain, name)) return null;
  switch (`${domain}:${name}`) {
    case 'style:padding':
      return 'number';
    case 'style:gap':
      return 'number';
    case 'style:overflow':
      return 'string';
    case 'style:backgroundColor':
      return 'string';
    case 'style:borderRadius':
      return 'cornerRadii';
    case 'style:borderTopLeftRadius':
      return 'cornerRadius';
    case 'style:borderTopRightRadius':
      return 'cornerRadius';
    case 'style:borderBottomRightRadius':
      return 'cornerRadius';
    case 'style:borderBottomLeftRadius':
      return 'cornerRadius';
    case 'style:borderWidth':
      return 'edgeNumbers';
    case 'style:borderTopWidth':
      return 'optionalNumber';
    case 'style:borderRightWidth':
      return 'optionalNumber';
    case 'style:borderBottomWidth':
      return 'optionalNumber';
    case 'style:borderLeftWidth':
      return 'optionalNumber';
    case 'style:borderColor':
      return 'edgeStrings';
    case 'style:borderTopColor':
      return 'optionalString';
    case 'style:borderRightColor':
      return 'optionalString';
    case 'style:borderBottomColor':
      return 'optionalString';
    case 'style:borderLeftColor':
      return 'optionalString';
    case 'style:borderStyle':
      return 'edgeStrings';
    case 'style:borderTopStyle':
      return 'optionalString';
    case 'style:borderRightStyle':
      return 'optionalString';
    case 'style:borderBottomStyle':
      return 'optionalString';
    case 'style:borderLeftStyle':
      return 'optionalString';
    case 'style:boxShadow':
      return 'shadowLayers';
    case 'props:text':
      return 'string';
    case 'style:fontSize':
      return 'number';
    case 'style:fontWeight':
      return 'integer';
    case 'style:maxLines':
      return 'integer';
    case 'style:textAlign':
      return 'string';
    case 'style:lineHeight':
      return 'number';
    case 'style:letterSpacing':
      return 'number';
    case 'style:color':
      return 'string';
    case 'props:disabled':
      return 'boolean';
    case 'props:url':
      return 'string';
    case 'props:placeholder':
      return 'string';
    case 'props:description':
      return 'string';
    case 'props:fit':
      return 'string';
    case 'props:loadAction':
      return 'string';
    case 'props:errorAction':
      return 'string';
    case 'props:orientation':
      return 'string';
    case 'props:items':
      return 'array';
    case 'props:label':
      return 'string';
    default:
      return null;
  }
}
export function applyGeneratedNodeProperty(
  current: GeneratedNodeProperties,
  component: string,
  domain: 'props' | 'style',
  name: string,
  value: unknown,
): { properties: GeneratedNodeProperties; update: GeneratedUpdate } | null {
  switch (`${domain}:${name}`) {
    case 'style:padding':
      if (
        ![
          'View',
          'Row',
          'Column',
          'Text',
          'Button',
          'Image',
          'Card',
          'List',
          'Scroll',
          'CatalogBadge',
          'CatalogContainer',
        ].includes(component)
      )
        return null;
      return {
        properties: {
          ...current,
          padding: typeof value === 'number' && Number.isFinite(value) ? (value as number) : 0,
        },
        update: 'component',
      };
    case 'style:gap':
      if (
        ![
          'View',
          'Row',
          'Column',
          'Text',
          'Button',
          'Image',
          'Card',
          'List',
          'Scroll',
          'CatalogBadge',
          'CatalogContainer',
        ].includes(component)
      )
        return null;
      return {
        properties: { ...current, gap: typeof value === 'number' && Number.isFinite(value) ? (value as number) : 0 },
        update: 'component',
      };
    case 'style:overflow':
      if (
        ![
          'View',
          'Row',
          'Column',
          'Text',
          'Button',
          'Image',
          'Card',
          'List',
          'Scroll',
          'CatalogBadge',
          'CatalogContainer',
        ].includes(component)
      )
        return null;
      return {
        properties: { ...current, overflow: typeof value === 'string' ? (value as string) : 'hidden' },
        update: 'appearance',
      };
    case 'style:backgroundColor':
      if (
        ![
          'View',
          'Row',
          'Column',
          'Text',
          'Button',
          'Image',
          'Card',
          'List',
          'Scroll',
          'CatalogBadge',
          'CatalogContainer',
        ].includes(component)
      )
        return null;
      return {
        properties: { ...current, backgroundColor: typeof value === 'string' ? (value as string) : '' },
        update: 'appearance',
      };
    case 'style:borderRadius':
      if (
        ![
          'View',
          'Row',
          'Column',
          'Text',
          'Button',
          'Image',
          'Card',
          'List',
          'Scroll',
          'CatalogBadge',
          'CatalogContainer',
        ].includes(component)
      )
        return null;
      return { properties: { ...current, borderRadius: parseCornerRadii(value) }, update: 'appearance' };
    case 'style:borderTopLeftRadius':
      if (
        ![
          'View',
          'Row',
          'Column',
          'Text',
          'Button',
          'Image',
          'Card',
          'List',
          'Scroll',
          'CatalogBadge',
          'CatalogContainer',
        ].includes(component)
      )
        return null;
      return { properties: { ...current, borderTopLeftRadius: parseCornerRadius(value) }, update: 'appearance' };
    case 'style:borderTopRightRadius':
      if (
        ![
          'View',
          'Row',
          'Column',
          'Text',
          'Button',
          'Image',
          'Card',
          'List',
          'Scroll',
          'CatalogBadge',
          'CatalogContainer',
        ].includes(component)
      )
        return null;
      return { properties: { ...current, borderTopRightRadius: parseCornerRadius(value) }, update: 'appearance' };
    case 'style:borderBottomRightRadius':
      if (
        ![
          'View',
          'Row',
          'Column',
          'Text',
          'Button',
          'Image',
          'Card',
          'List',
          'Scroll',
          'CatalogBadge',
          'CatalogContainer',
        ].includes(component)
      )
        return null;
      return { properties: { ...current, borderBottomRightRadius: parseCornerRadius(value) }, update: 'appearance' };
    case 'style:borderBottomLeftRadius':
      if (
        ![
          'View',
          'Row',
          'Column',
          'Text',
          'Button',
          'Image',
          'Card',
          'List',
          'Scroll',
          'CatalogBadge',
          'CatalogContainer',
        ].includes(component)
      )
        return null;
      return { properties: { ...current, borderBottomLeftRadius: parseCornerRadius(value) }, update: 'appearance' };
    case 'style:borderWidth':
      if (
        ![
          'View',
          'Row',
          'Column',
          'Text',
          'Button',
          'Image',
          'Card',
          'List',
          'Scroll',
          'CatalogBadge',
          'CatalogContainer',
        ].includes(component)
      )
        return null;
      return { properties: { ...current, borderWidth: parseEdgeNumbers(value) }, update: 'componentAndAppearance' };
    case 'style:borderTopWidth':
      if (
        ![
          'View',
          'Row',
          'Column',
          'Text',
          'Button',
          'Image',
          'Card',
          'List',
          'Scroll',
          'CatalogBadge',
          'CatalogContainer',
        ].includes(component)
      )
        return null;
      return {
        properties: { ...current, borderTopWidth: parseOptionalNumber(value) },
        update: 'componentAndAppearance',
      };
    case 'style:borderRightWidth':
      if (
        ![
          'View',
          'Row',
          'Column',
          'Text',
          'Button',
          'Image',
          'Card',
          'List',
          'Scroll',
          'CatalogBadge',
          'CatalogContainer',
        ].includes(component)
      )
        return null;
      return {
        properties: { ...current, borderRightWidth: parseOptionalNumber(value) },
        update: 'componentAndAppearance',
      };
    case 'style:borderBottomWidth':
      if (
        ![
          'View',
          'Row',
          'Column',
          'Text',
          'Button',
          'Image',
          'Card',
          'List',
          'Scroll',
          'CatalogBadge',
          'CatalogContainer',
        ].includes(component)
      )
        return null;
      return {
        properties: { ...current, borderBottomWidth: parseOptionalNumber(value) },
        update: 'componentAndAppearance',
      };
    case 'style:borderLeftWidth':
      if (
        ![
          'View',
          'Row',
          'Column',
          'Text',
          'Button',
          'Image',
          'Card',
          'List',
          'Scroll',
          'CatalogBadge',
          'CatalogContainer',
        ].includes(component)
      )
        return null;
      return {
        properties: { ...current, borderLeftWidth: parseOptionalNumber(value) },
        update: 'componentAndAppearance',
      };
    case 'style:borderColor':
      if (
        ![
          'View',
          'Row',
          'Column',
          'Text',
          'Button',
          'Image',
          'Card',
          'List',
          'Scroll',
          'CatalogBadge',
          'CatalogContainer',
        ].includes(component)
      )
        return null;
      return { properties: { ...current, borderColor: parseEdgeStrings(value) }, update: 'appearance' };
    case 'style:borderTopColor':
      if (
        ![
          'View',
          'Row',
          'Column',
          'Text',
          'Button',
          'Image',
          'Card',
          'List',
          'Scroll',
          'CatalogBadge',
          'CatalogContainer',
        ].includes(component)
      )
        return null;
      return { properties: { ...current, borderTopColor: parseOptionalString(value) }, update: 'appearance' };
    case 'style:borderRightColor':
      if (
        ![
          'View',
          'Row',
          'Column',
          'Text',
          'Button',
          'Image',
          'Card',
          'List',
          'Scroll',
          'CatalogBadge',
          'CatalogContainer',
        ].includes(component)
      )
        return null;
      return { properties: { ...current, borderRightColor: parseOptionalString(value) }, update: 'appearance' };
    case 'style:borderBottomColor':
      if (
        ![
          'View',
          'Row',
          'Column',
          'Text',
          'Button',
          'Image',
          'Card',
          'List',
          'Scroll',
          'CatalogBadge',
          'CatalogContainer',
        ].includes(component)
      )
        return null;
      return { properties: { ...current, borderBottomColor: parseOptionalString(value) }, update: 'appearance' };
    case 'style:borderLeftColor':
      if (
        ![
          'View',
          'Row',
          'Column',
          'Text',
          'Button',
          'Image',
          'Card',
          'List',
          'Scroll',
          'CatalogBadge',
          'CatalogContainer',
        ].includes(component)
      )
        return null;
      return { properties: { ...current, borderLeftColor: parseOptionalString(value) }, update: 'appearance' };
    case 'style:borderStyle':
      if (
        ![
          'View',
          'Row',
          'Column',
          'Text',
          'Button',
          'Image',
          'Card',
          'List',
          'Scroll',
          'CatalogBadge',
          'CatalogContainer',
        ].includes(component)
      )
        return null;
      return { properties: { ...current, borderStyle: parseEdgeStrings(value) }, update: 'componentAndAppearance' };
    case 'style:borderTopStyle':
      if (
        ![
          'View',
          'Row',
          'Column',
          'Text',
          'Button',
          'Image',
          'Card',
          'List',
          'Scroll',
          'CatalogBadge',
          'CatalogContainer',
        ].includes(component)
      )
        return null;
      return {
        properties: { ...current, borderTopStyle: parseOptionalString(value) },
        update: 'componentAndAppearance',
      };
    case 'style:borderRightStyle':
      if (
        ![
          'View',
          'Row',
          'Column',
          'Text',
          'Button',
          'Image',
          'Card',
          'List',
          'Scroll',
          'CatalogBadge',
          'CatalogContainer',
        ].includes(component)
      )
        return null;
      return {
        properties: { ...current, borderRightStyle: parseOptionalString(value) },
        update: 'componentAndAppearance',
      };
    case 'style:borderBottomStyle':
      if (
        ![
          'View',
          'Row',
          'Column',
          'Text',
          'Button',
          'Image',
          'Card',
          'List',
          'Scroll',
          'CatalogBadge',
          'CatalogContainer',
        ].includes(component)
      )
        return null;
      return {
        properties: { ...current, borderBottomStyle: parseOptionalString(value) },
        update: 'componentAndAppearance',
      };
    case 'style:borderLeftStyle':
      if (
        ![
          'View',
          'Row',
          'Column',
          'Text',
          'Button',
          'Image',
          'Card',
          'List',
          'Scroll',
          'CatalogBadge',
          'CatalogContainer',
        ].includes(component)
      )
        return null;
      return {
        properties: { ...current, borderLeftStyle: parseOptionalString(value) },
        update: 'componentAndAppearance',
      };
    case 'style:boxShadow':
      if (
        ![
          'View',
          'Row',
          'Column',
          'Text',
          'Button',
          'Image',
          'Card',
          'List',
          'Scroll',
          'CatalogBadge',
          'CatalogContainer',
        ].includes(component)
      )
        return null;
      return { properties: { ...current, boxShadow: parseShadowLayers(value) }, update: 'appearance' };
    case 'props:text':
      if (!['Text', 'Button'].includes(component)) return null;
      return {
        properties: { ...current, text: typeof value === 'string' ? (value as string) : '' },
        update: 'component',
      };
    case 'style:fontSize':
      if (!['Text', 'Button'].includes(component)) return null;
      return {
        properties: {
          ...current,
          fontSize: typeof value === 'number' && Number.isFinite(value) ? (value as number) : 15,
        },
        update: 'component',
      };
    case 'style:fontWeight':
      if (!['Text', 'Button'].includes(component)) return null;
      return {
        properties: {
          ...current,
          fontWeight: typeof value === 'number' && Number.isInteger(value) ? (value as number) : 400,
        },
        update: 'component',
      };
    case 'style:maxLines':
      if (!['Text', 'Button'].includes(component)) return null;
      return {
        properties: {
          ...current,
          maxLines: typeof value === 'number' && Number.isInteger(value) ? (value as number) : 0,
        },
        update: 'component',
      };
    case 'style:textAlign':
      if (!['Text'].includes(component)) return null;
      return {
        properties: { ...current, textAlign: typeof value === 'string' ? (value as string) : 'left' },
        update: 'component',
      };
    case 'style:lineHeight':
      if (!['Text'].includes(component)) return null;
      return {
        properties: {
          ...current,
          lineHeight: typeof value === 'number' && Number.isFinite(value) ? (value as number) : 0,
        },
        update: 'component',
      };
    case 'style:letterSpacing':
      if (!['Text'].includes(component)) return null;
      return {
        properties: {
          ...current,
          letterSpacing: typeof value === 'number' && Number.isFinite(value) ? (value as number) : 0,
        },
        update: 'component',
      };
    case 'style:color':
      if (!['Text'].includes(component)) return null;
      return {
        properties: { ...current, color: typeof value === 'string' ? (value as string) : '' },
        update: 'component',
      };
    case 'props:disabled':
      if (!['Button'].includes(component)) return null;
      return {
        properties: { ...current, disabled: typeof value === 'boolean' ? (value as boolean) : false },
        update: 'interaction',
      };
    case 'props:url':
      if (!['Image'].includes(component)) return null;
      return {
        properties: { ...current, url: typeof value === 'string' ? (value as string) : '' },
        update: 'component',
      };
    case 'props:placeholder':
      if (!['Image'].includes(component)) return null;
      return {
        properties: { ...current, placeholder: typeof value === 'string' ? (value as string) : '' },
        update: 'component',
      };
    case 'props:description':
      if (!['Image'].includes(component)) return null;
      return {
        properties: { ...current, description: typeof value === 'string' ? (value as string) : '' },
        update: 'component',
      };
    case 'props:fit':
      if (!['Image'].includes(component)) return null;
      return {
        properties: { ...current, fit: typeof value === 'string' ? (value as string) : 'fill' },
        update: 'component',
      };
    case 'props:loadAction':
      if (!['Image'].includes(component)) return null;
      return {
        properties: { ...current, loadAction: typeof value === 'string' ? (value as string) : '' },
        update: 'none',
      };
    case 'props:errorAction':
      if (!['Image'].includes(component)) return null;
      return {
        properties: { ...current, errorAction: typeof value === 'string' ? (value as string) : '' },
        update: 'none',
      };
    case 'props:orientation':
      if (!['List', 'Scroll'].includes(component)) return null;
      return {
        properties: { ...current, orientation: typeof value === 'string' ? (value as string) : 'vertical' },
        update: 'component',
      };
    case 'props:label':
      if (!['CatalogBadge'].includes(component)) return null;
      return {
        properties: { ...current, label: typeof value === 'string' ? (value as string) : '' },
        update: 'component',
      };
    default:
      return null;
  }
}
