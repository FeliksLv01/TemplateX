import { parseRichSpans, type RichSpans } from './rich_spans';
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
import type { Orientation, Overflow, CheckBoxShape, ImageFit, TextAlign } from '../../catalog/shared/types';

export type GeneratedUpdate = 'none' | 'component' | 'appearance' | 'interaction' | 'componentAndAppearance';
function propertySlot(component: string, domain: string, name: string) {
  switch (component + ':' + domain + ':' + name) {
    case 'Divider:props:color':
      return 'props:dividerColor';
    case 'Divider:props:orientation':
      return 'props:dividerOrientation';
    case 'Slider:props:value':
      return 'props:sliderValue';
    case 'Divider:props:dividerColor':
      return '';
    case 'Divider:props:dividerOrientation':
      return '';
    case 'Slider:props:sliderValue':
      return '';
    default:
      return domain + ':' + name;
  }
}
import type { GeneratedViewProperties } from '../../catalog/components/view';
export type { GeneratedViewProperties } from '../../catalog/components/view';
import type { GeneratedRowProperties } from '../../catalog/components/row';
export type { GeneratedRowProperties } from '../../catalog/components/row';
import type { GeneratedColumnProperties } from '../../catalog/components/column';
export type { GeneratedColumnProperties } from '../../catalog/components/column';
import type { GeneratedTextProperties } from '../../catalog/components/text';
export type { GeneratedTextProperties } from '../../catalog/components/text';
import type { GeneratedButtonProperties } from '../../catalog/components/button';
export type { GeneratedButtonProperties } from '../../catalog/components/button';
import type { GeneratedImageProperties } from '../../catalog/components/image';
export type { GeneratedImageProperties } from '../../catalog/components/image';
import type { GeneratedCardProperties } from '../../catalog/components/card';
export type { GeneratedCardProperties } from '../../catalog/components/card';
import type { GeneratedListProperties } from '../../catalog/components/list';
export type { GeneratedListProperties } from '../../catalog/components/list';
import type { GeneratedScrollProperties } from '../../catalog/components/scroll';
export type { GeneratedScrollProperties } from '../../catalog/components/scroll';
import type { GeneratedCatalogBadgeProperties } from '../../catalog/components/catalogBadge';
export type { GeneratedCatalogBadgeProperties } from '../../catalog/components/catalogBadge';
import type { GeneratedCatalogContainerProperties } from '../../catalog/components/catalogContainer';
export type { GeneratedCatalogContainerProperties } from '../../catalog/components/catalogContainer';
import type { GeneratedCheckBoxProperties } from '../../catalog/components/checkBox';
export type { GeneratedCheckBoxProperties } from '../../catalog/components/checkBox';
import type { GeneratedDividerProperties } from '../../catalog/components/divider';
export type { GeneratedDividerProperties } from '../../catalog/components/divider';
import type { GeneratedSliderProperties } from '../../catalog/components/slider';
export type { GeneratedSliderProperties } from '../../catalog/components/slider';
import type { GeneratedTabsProperties } from '../../catalog/components/tabs';
export type { GeneratedTabsProperties } from '../../catalog/components/tabs';
import type { GeneratedTextFieldProperties } from '../../catalog/components/textField';
export type { GeneratedTextFieldProperties } from '../../catalog/components/textField';
import type { GeneratedRichTextProperties } from '../../catalog/components/richText';
export type { GeneratedRichTextProperties } from '../../catalog/components/richText';
import type { GeneratedSwitchProperties } from '../../catalog/components/switch';
export type { GeneratedSwitchProperties } from '../../catalog/components/switch';
export interface GeneratedNodeProperties {
  padding: number;
  gap: number;
  position: string;
  top: number | null;
  right: number | null;
  bottom: number | null;
  left: number | null;
  display: string;
  opacity: number;
  overflow: Overflow;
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
  textAlign: TextAlign;
  lineHeight: number;
  letterSpacing: number;
  color: string;
  disabled: boolean;
  url: string;
  placeholder: string;
  description: string;
  fit: ImageFit;
  loadAction: string;
  errorAction: string;
  scrollBarEnable: boolean;
  orientation: Orientation;
  spanCount: number;
  label: string;
  checked: boolean;
  indeterminate: boolean;
  shape: CheckBoxShape;
  changeAction: string;
  checkedColor: string;
  uncheckedBorderColor: string;
  checkmarkColor: string;
  disabledFillColor: string;
  thickness: number;
  dividerColor: string;
  axis: Orientation;
  dividerOrientation: Orientation;
  changeEndAction: string;
  step: number | null;
  max: number;
  min: number;
  sliderValue: number;
  inactiveTrackColor: string;
  activeTrackColor: string;
  thumbColor: string;
  selectedIndex: number;
  titles: string;
  tabBarHeight: number;
  indicatorColor: string;
  activeTextColor: string;
  inactiveTextColor: string;
  value: string;
  readOnly: boolean;
  inputAction: string;
  spans: RichSpans | null;
  offColor: string;
  onColor: string;
}
export function selectViewProperties(current: GeneratedNodeProperties): GeneratedViewProperties {
  return {
    padding: current.padding,
    gap: current.gap,
    overflow: current.overflow,
    position: current.position,
    top: current.top,
    right: current.right,
    bottom: current.bottom,
    left: current.left,
    opacity: current.opacity,
    display: current.display,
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
    position: current.position,
    top: current.top,
    right: current.right,
    bottom: current.bottom,
    left: current.left,
    opacity: current.opacity,
    display: current.display,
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
    position: current.position,
    top: current.top,
    right: current.right,
    bottom: current.bottom,
    left: current.left,
    opacity: current.opacity,
    display: current.display,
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
    text: current.text,
    fontSize: current.fontSize,
    fontWeight: current.fontWeight,
    maxLines: current.maxLines,
    textAlign: current.textAlign,
    lineHeight: current.lineHeight,
    letterSpacing: current.letterSpacing,
    color: current.color,
    padding: current.padding,
    gap: current.gap,
    overflow: current.overflow,
    position: current.position,
    top: current.top,
    right: current.right,
    bottom: current.bottom,
    left: current.left,
    opacity: current.opacity,
    display: current.display,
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
export function selectButtonProperties(current: GeneratedNodeProperties): GeneratedButtonProperties {
  return {
    text: current.text,
    disabled: current.disabled,
    fontSize: current.fontSize,
    fontWeight: current.fontWeight,
    maxLines: current.maxLines,
    color: current.color,
    padding: current.padding,
    gap: current.gap,
    overflow: current.overflow,
    position: current.position,
    top: current.top,
    right: current.right,
    bottom: current.bottom,
    left: current.left,
    opacity: current.opacity,
    display: current.display,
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
export function selectImageProperties(current: GeneratedNodeProperties): GeneratedImageProperties {
  return {
    url: current.url,
    placeholder: current.placeholder,
    description: current.description,
    fit: current.fit,
    loadAction: current.loadAction,
    errorAction: current.errorAction,
    padding: current.padding,
    gap: current.gap,
    overflow: current.overflow,
    position: current.position,
    top: current.top,
    right: current.right,
    bottom: current.bottom,
    left: current.left,
    opacity: current.opacity,
    display: current.display,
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
export function selectCardProperties(current: GeneratedNodeProperties): GeneratedCardProperties {
  return {
    padding: current.padding,
    gap: current.gap,
    overflow: current.overflow,
    position: current.position,
    top: current.top,
    right: current.right,
    bottom: current.bottom,
    left: current.left,
    opacity: current.opacity,
    display: current.display,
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
    orientation: current.orientation,
    scrollBarEnable: current.scrollBarEnable,
    spanCount: current.spanCount,
    padding: current.padding,
    gap: current.gap,
    overflow: current.overflow,
    position: current.position,
    top: current.top,
    right: current.right,
    bottom: current.bottom,
    left: current.left,
    opacity: current.opacity,
    display: current.display,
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
export function selectScrollProperties(current: GeneratedNodeProperties): GeneratedScrollProperties {
  return {
    orientation: current.orientation,
    scrollBarEnable: current.scrollBarEnable,
    padding: current.padding,
    gap: current.gap,
    overflow: current.overflow,
    position: current.position,
    top: current.top,
    right: current.right,
    bottom: current.bottom,
    left: current.left,
    opacity: current.opacity,
    display: current.display,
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
export function selectCatalogBadgeProperties(current: GeneratedNodeProperties): GeneratedCatalogBadgeProperties {
  return {
    label: current.label,
    padding: current.padding,
    gap: current.gap,
    overflow: current.overflow,
    position: current.position,
    top: current.top,
    right: current.right,
    bottom: current.bottom,
    left: current.left,
    opacity: current.opacity,
    display: current.display,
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
export function selectCatalogContainerProperties(
  current: GeneratedNodeProperties,
): GeneratedCatalogContainerProperties {
  return {
    padding: current.padding,
    gap: current.gap,
    overflow: current.overflow,
    position: current.position,
    top: current.top,
    right: current.right,
    bottom: current.bottom,
    left: current.left,
    opacity: current.opacity,
    display: current.display,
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
export function selectCheckBoxProperties(current: GeneratedNodeProperties): GeneratedCheckBoxProperties {
  return {
    checked: current.checked,
    indeterminate: current.indeterminate,
    disabled: current.disabled,
    shape: current.shape,
    description: current.description,
    changeAction: current.changeAction,
    checkedColor: current.checkedColor,
    uncheckedBorderColor: current.uncheckedBorderColor,
    checkmarkColor: current.checkmarkColor,
    disabledFillColor: current.disabledFillColor,
    padding: current.padding,
    gap: current.gap,
    overflow: current.overflow,
    position: current.position,
    top: current.top,
    right: current.right,
    bottom: current.bottom,
    left: current.left,
    opacity: current.opacity,
    display: current.display,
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
export function selectDividerProperties(current: GeneratedNodeProperties): GeneratedDividerProperties {
  return {
    axis: current.axis,
    orientation: current.dividerOrientation,
    thickness: current.thickness,
    color: current.dividerColor,
    padding: current.padding,
    gap: current.gap,
    overflow: current.overflow,
    position: current.position,
    top: current.top,
    right: current.right,
    bottom: current.bottom,
    left: current.left,
    opacity: current.opacity,
    display: current.display,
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
export function selectSliderProperties(current: GeneratedNodeProperties): GeneratedSliderProperties {
  return {
    value: current.sliderValue,
    min: current.min,
    max: current.max,
    step: current.step,
    disabled: current.disabled,
    description: current.description,
    changeAction: current.changeAction,
    changeEndAction: current.changeEndAction,
    activeTrackColor: current.activeTrackColor,
    inactiveTrackColor: current.inactiveTrackColor,
    thumbColor: current.thumbColor,
    padding: current.padding,
    gap: current.gap,
    overflow: current.overflow,
    position: current.position,
    top: current.top,
    right: current.right,
    bottom: current.bottom,
    left: current.left,
    opacity: current.opacity,
    display: current.display,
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
export function selectTabsProperties(current: GeneratedNodeProperties): GeneratedTabsProperties {
  return {
    selectedIndex: current.selectedIndex,
    titles: current.titles,
    tabBarHeight: current.tabBarHeight,
    changeAction: current.changeAction,
    indicatorColor: current.indicatorColor,
    activeTextColor: current.activeTextColor,
    inactiveTextColor: current.inactiveTextColor,
    padding: current.padding,
    gap: current.gap,
    overflow: current.overflow,
    position: current.position,
    top: current.top,
    right: current.right,
    bottom: current.bottom,
    left: current.left,
    opacity: current.opacity,
    display: current.display,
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
export function selectTextFieldProperties(current: GeneratedNodeProperties): GeneratedTextFieldProperties {
  return {
    value: current.value,
    placeholder: current.placeholder,
    disabled: current.disabled,
    readOnly: current.readOnly,
    inputAction: current.inputAction,
    fontSize: current.fontSize,
    fontWeight: current.fontWeight,
    color: current.color,
    textAlign: current.textAlign,
    letterSpacing: current.letterSpacing,
    padding: current.padding,
    gap: current.gap,
    overflow: current.overflow,
    position: current.position,
    top: current.top,
    right: current.right,
    bottom: current.bottom,
    left: current.left,
    opacity: current.opacity,
    display: current.display,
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
export function selectRichTextProperties(current: GeneratedNodeProperties): GeneratedRichTextProperties {
  return {
    spans: current.spans,
    fontSize: current.fontSize,
    fontWeight: current.fontWeight,
    maxLines: current.maxLines,
    textAlign: current.textAlign,
    lineHeight: current.lineHeight,
    letterSpacing: current.letterSpacing,
    color: current.color,
    padding: current.padding,
    gap: current.gap,
    overflow: current.overflow,
    position: current.position,
    top: current.top,
    right: current.right,
    bottom: current.bottom,
    left: current.left,
    opacity: current.opacity,
    display: current.display,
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
export function selectSwitchProperties(current: GeneratedNodeProperties): GeneratedSwitchProperties {
  return {
    checked: current.checked,
    disabled: current.disabled,
    description: current.description,
    changeAction: current.changeAction,
    onColor: current.onColor,
    offColor: current.offColor,
    thumbColor: current.thumbColor,
    padding: current.padding,
    gap: current.gap,
    overflow: current.overflow,
    position: current.position,
    top: current.top,
    right: current.right,
    bottom: current.bottom,
    left: current.left,
    opacity: current.opacity,
    display: current.display,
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
    position: 'relative',
    top: null,
    right: null,
    bottom: null,
    left: null,
    display: 'flex',
    opacity: 1,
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
    scrollBarEnable: true,
    orientation: 'vertical',
    spanCount: 1,
    label: '',
    checked: false,
    indeterminate: false,
    shape: 'circle',
    changeAction: '',
    checkedColor: '#3077F1',
    uncheckedBorderColor: '#CCCCCC',
    checkmarkColor: '#FFFFFF',
    disabledFillColor: '#F2F2F2',
    thickness: 1,
    dividerColor: '#E5E5E5',
    axis: 'horizontal',
    dividerOrientation: 'horizontal',
    changeEndAction: '',
    step: null,
    max: 100,
    min: 0,
    sliderValue: 0,
    inactiveTrackColor: '',
    activeTrackColor: '',
    thumbColor: '',
    selectedIndex: 0,
    titles: '',
    tabBarHeight: 44,
    indicatorColor: '#FF2442',
    activeTextColor: '#1F2329',
    inactiveTextColor: '#8F959E',
    value: '',
    readOnly: false,
    inputAction: '',
    spans: null,
    offColor: '',
    onColor: '',
  };
}
export function supportsGeneratedNodeProperty(component: string, domain: 'props' | 'style', name: string): boolean {
  switch (propertySlot(component, domain, name)) {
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
        'CheckBox',
        'Divider',
        'Slider',
        'Tabs',
        'TextField',
        'RichText',
        'Switch',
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
        'CheckBox',
        'Divider',
        'Slider',
        'Tabs',
        'TextField',
        'RichText',
        'Switch',
      ].includes(component);
    case 'style:position':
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
        'CheckBox',
        'Divider',
        'Slider',
        'Tabs',
        'TextField',
        'RichText',
        'Switch',
      ].includes(component);
    case 'style:top':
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
        'CheckBox',
        'Divider',
        'Slider',
        'Tabs',
        'TextField',
        'RichText',
        'Switch',
      ].includes(component);
    case 'style:right':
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
        'CheckBox',
        'Divider',
        'Slider',
        'Tabs',
        'TextField',
        'RichText',
        'Switch',
      ].includes(component);
    case 'style:bottom':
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
        'CheckBox',
        'Divider',
        'Slider',
        'Tabs',
        'TextField',
        'RichText',
        'Switch',
      ].includes(component);
    case 'style:left':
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
        'CheckBox',
        'Divider',
        'Slider',
        'Tabs',
        'TextField',
        'RichText',
        'Switch',
      ].includes(component);
    case 'style:display':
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
        'CheckBox',
        'Divider',
        'Slider',
        'Tabs',
        'TextField',
        'RichText',
        'Switch',
      ].includes(component);
    case 'style:opacity':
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
        'CheckBox',
        'Divider',
        'Slider',
        'Tabs',
        'TextField',
        'RichText',
        'Switch',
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
        'CheckBox',
        'Divider',
        'Slider',
        'Tabs',
        'TextField',
        'RichText',
        'Switch',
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
        'CheckBox',
        'Divider',
        'Slider',
        'Tabs',
        'TextField',
        'RichText',
        'Switch',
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
        'CheckBox',
        'Divider',
        'Slider',
        'Tabs',
        'TextField',
        'RichText',
        'Switch',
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
        'CheckBox',
        'Divider',
        'Slider',
        'Tabs',
        'TextField',
        'RichText',
        'Switch',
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
        'CheckBox',
        'Divider',
        'Slider',
        'Tabs',
        'TextField',
        'RichText',
        'Switch',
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
        'CheckBox',
        'Divider',
        'Slider',
        'Tabs',
        'TextField',
        'RichText',
        'Switch',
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
        'CheckBox',
        'Divider',
        'Slider',
        'Tabs',
        'TextField',
        'RichText',
        'Switch',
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
        'CheckBox',
        'Divider',
        'Slider',
        'Tabs',
        'TextField',
        'RichText',
        'Switch',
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
        'CheckBox',
        'Divider',
        'Slider',
        'Tabs',
        'TextField',
        'RichText',
        'Switch',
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
        'CheckBox',
        'Divider',
        'Slider',
        'Tabs',
        'TextField',
        'RichText',
        'Switch',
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
        'CheckBox',
        'Divider',
        'Slider',
        'Tabs',
        'TextField',
        'RichText',
        'Switch',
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
        'CheckBox',
        'Divider',
        'Slider',
        'Tabs',
        'TextField',
        'RichText',
        'Switch',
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
        'CheckBox',
        'Divider',
        'Slider',
        'Tabs',
        'TextField',
        'RichText',
        'Switch',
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
        'CheckBox',
        'Divider',
        'Slider',
        'Tabs',
        'TextField',
        'RichText',
        'Switch',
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
        'CheckBox',
        'Divider',
        'Slider',
        'Tabs',
        'TextField',
        'RichText',
        'Switch',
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
        'CheckBox',
        'Divider',
        'Slider',
        'Tabs',
        'TextField',
        'RichText',
        'Switch',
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
        'CheckBox',
        'Divider',
        'Slider',
        'Tabs',
        'TextField',
        'RichText',
        'Switch',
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
        'CheckBox',
        'Divider',
        'Slider',
        'Tabs',
        'TextField',
        'RichText',
        'Switch',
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
        'CheckBox',
        'Divider',
        'Slider',
        'Tabs',
        'TextField',
        'RichText',
        'Switch',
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
        'CheckBox',
        'Divider',
        'Slider',
        'Tabs',
        'TextField',
        'RichText',
        'Switch',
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
        'CheckBox',
        'Divider',
        'Slider',
        'Tabs',
        'TextField',
        'RichText',
        'Switch',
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
        'CheckBox',
        'Divider',
        'Slider',
        'Tabs',
        'TextField',
        'RichText',
        'Switch',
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
        'CheckBox',
        'Divider',
        'Slider',
        'Tabs',
        'TextField',
        'RichText',
        'Switch',
      ].includes(component);
    case 'props:text':
      return ['Text', 'Button'].includes(component);
    case 'style:fontSize':
      return ['Text', 'Button', 'TextField', 'RichText'].includes(component);
    case 'style:fontWeight':
      return ['Text', 'Button', 'TextField', 'RichText'].includes(component);
    case 'style:maxLines':
      return ['Text', 'Button', 'RichText'].includes(component);
    case 'style:textAlign':
      return ['Text', 'TextField', 'RichText'].includes(component);
    case 'style:lineHeight':
      return ['Text', 'RichText'].includes(component);
    case 'style:letterSpacing':
      return ['Text', 'TextField', 'RichText'].includes(component);
    case 'style:color':
      return ['Text', 'Button', 'TextField', 'RichText'].includes(component);
    case 'props:disabled':
      return ['Button', 'CheckBox', 'Slider', 'TextField', 'Switch'].includes(component);
    case 'props:url':
      return ['Image'].includes(component);
    case 'props:placeholder':
      return ['Image', 'TextField'].includes(component);
    case 'props:description':
      return ['Image', 'CheckBox', 'Slider', 'Switch'].includes(component);
    case 'props:fit':
      return ['Image'].includes(component);
    case 'props:loadAction':
      return ['Image'].includes(component);
    case 'props:errorAction':
      return ['Image'].includes(component);
    case 'props:scrollBarEnable':
      return ['List', 'Scroll'].includes(component);
    case 'props:orientation':
      return ['List', 'Scroll'].includes(component);
    case 'props:spanCount':
      return ['List'].includes(component);
    case 'props:items':
      return ['List'].includes(component);
    case 'props:label':
      return ['CatalogBadge'].includes(component);
    case 'props:checked':
      return ['CheckBox', 'Switch'].includes(component);
    case 'props:indeterminate':
      return ['CheckBox'].includes(component);
    case 'props:shape':
      return ['CheckBox'].includes(component);
    case 'props:changeAction':
      return ['CheckBox', 'Slider', 'Tabs', 'Switch'].includes(component);
    case 'style:checkedColor':
      return ['CheckBox'].includes(component);
    case 'style:uncheckedBorderColor':
      return ['CheckBox'].includes(component);
    case 'style:checkmarkColor':
      return ['CheckBox'].includes(component);
    case 'style:disabledFillColor':
      return ['CheckBox'].includes(component);
    case 'props:thickness':
      return ['Divider'].includes(component);
    case 'props:dividerColor':
      return ['Divider'].includes(component);
    case 'props:axis':
      return ['Divider'].includes(component);
    case 'props:dividerOrientation':
      return ['Divider'].includes(component);
    case 'props:changeEndAction':
      return ['Slider'].includes(component);
    case 'props:step':
      return ['Slider'].includes(component);
    case 'props:max':
      return ['Slider'].includes(component);
    case 'props:min':
      return ['Slider'].includes(component);
    case 'props:sliderValue':
      return ['Slider'].includes(component);
    case 'style:inactiveTrackColor':
      return ['Slider'].includes(component);
    case 'style:activeTrackColor':
      return ['Slider'].includes(component);
    case 'style:thumbColor':
      return ['Slider', 'Switch'].includes(component);
    case 'props:selectedIndex':
      return ['Tabs'].includes(component);
    case 'props:titles':
      return ['Tabs'].includes(component);
    case 'props:tabBarHeight':
      return ['Tabs'].includes(component);
    case 'style:indicatorColor':
      return ['Tabs'].includes(component);
    case 'style:activeTextColor':
      return ['Tabs'].includes(component);
    case 'style:inactiveTextColor':
      return ['Tabs'].includes(component);
    case 'props:value':
      return ['TextField'].includes(component);
    case 'props:readOnly':
      return ['TextField'].includes(component);
    case 'props:inputAction':
      return ['TextField'].includes(component);
    case 'props:spans':
      return ['RichText'].includes(component);
    case 'style:offColor':
      return ['Switch'].includes(component);
    case 'style:onColor':
      return ['Switch'].includes(component);
    default:
      return false;
  }
}
export function generatedNodePropertyType(component: string, domain: 'props' | 'style', name: string): string | null {
  if (!supportsGeneratedNodeProperty(component, domain, name)) return null;
  switch (propertySlot(component, domain, name)) {
    case 'style:padding':
      return 'number';
    case 'style:gap':
      return 'number';
    case 'style:position':
      return 'string';
    case 'style:top':
      return 'optionalNumber';
    case 'style:right':
      return 'optionalNumber';
    case 'style:bottom':
      return 'optionalNumber';
    case 'style:left':
      return 'optionalNumber';
    case 'style:display':
      return 'string';
    case 'style:opacity':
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
    case 'props:scrollBarEnable':
      return 'boolean';
    case 'props:orientation':
      return 'string';
    case 'props:spanCount':
      return 'integer';
    case 'props:items':
      return 'array';
    case 'props:label':
      return 'string';
    case 'props:checked':
      return 'boolean';
    case 'props:indeterminate':
      return 'boolean';
    case 'props:shape':
      return 'string';
    case 'props:changeAction':
      return 'string';
    case 'style:checkedColor':
      return 'string';
    case 'style:uncheckedBorderColor':
      return 'string';
    case 'style:checkmarkColor':
      return 'string';
    case 'style:disabledFillColor':
      return 'string';
    case 'props:thickness':
      return 'number';
    case 'props:dividerColor':
      return 'string';
    case 'props:axis':
      return 'string';
    case 'props:dividerOrientation':
      return 'string';
    case 'props:changeEndAction':
      return 'string';
    case 'props:step':
      return 'optionalNumber';
    case 'props:max':
      return 'number';
    case 'props:min':
      return 'number';
    case 'props:sliderValue':
      return 'number';
    case 'style:inactiveTrackColor':
      return 'string';
    case 'style:activeTrackColor':
      return 'string';
    case 'style:thumbColor':
      return 'string';
    case 'props:selectedIndex':
      return 'integer';
    case 'props:titles':
      return 'string';
    case 'props:tabBarHeight':
      return 'number';
    case 'style:indicatorColor':
      return 'string';
    case 'style:activeTextColor':
      return 'string';
    case 'style:inactiveTextColor':
      return 'string';
    case 'props:value':
      return 'string';
    case 'props:readOnly':
      return 'boolean';
    case 'props:inputAction':
      return 'string';
    case 'props:spans':
      return 'richSpans';
    case 'style:offColor':
      return 'string';
    case 'style:onColor':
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
  switch (propertySlot(component, domain, name)) {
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
          'CheckBox',
          'Divider',
          'Slider',
          'Tabs',
          'TextField',
          'RichText',
          'Switch',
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
          'CheckBox',
          'Divider',
          'Slider',
          'Tabs',
          'TextField',
          'RichText',
          'Switch',
        ].includes(component)
      )
        return null;
      return {
        properties: { ...current, gap: typeof value === 'number' && Number.isFinite(value) ? (value as number) : 0 },
        update: 'component',
      };
    case 'style:position':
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
          'CheckBox',
          'Divider',
          'Slider',
          'Tabs',
          'TextField',
          'RichText',
          'Switch',
        ].includes(component)
      )
        return null;
      return {
        properties: { ...current, position: typeof value === 'string' ? (value as string) : 'relative' },
        update: 'none',
      };
    case 'style:top':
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
          'CheckBox',
          'Divider',
          'Slider',
          'Tabs',
          'TextField',
          'RichText',
          'Switch',
        ].includes(component)
      )
        return null;
      return { properties: { ...current, top: parseOptionalNumber(value) }, update: 'none' };
    case 'style:right':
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
          'CheckBox',
          'Divider',
          'Slider',
          'Tabs',
          'TextField',
          'RichText',
          'Switch',
        ].includes(component)
      )
        return null;
      return { properties: { ...current, right: parseOptionalNumber(value) }, update: 'none' };
    case 'style:bottom':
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
          'CheckBox',
          'Divider',
          'Slider',
          'Tabs',
          'TextField',
          'RichText',
          'Switch',
        ].includes(component)
      )
        return null;
      return { properties: { ...current, bottom: parseOptionalNumber(value) }, update: 'none' };
    case 'style:left':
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
          'CheckBox',
          'Divider',
          'Slider',
          'Tabs',
          'TextField',
          'RichText',
          'Switch',
        ].includes(component)
      )
        return null;
      return { properties: { ...current, left: parseOptionalNumber(value) }, update: 'none' };
    case 'style:display':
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
          'CheckBox',
          'Divider',
          'Slider',
          'Tabs',
          'TextField',
          'RichText',
          'Switch',
        ].includes(component)
      )
        return null;
      return {
        properties: { ...current, display: typeof value === 'string' ? (value as string) : 'flex' },
        update: 'appearance',
      };
    case 'style:opacity':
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
          'CheckBox',
          'Divider',
          'Slider',
          'Tabs',
          'TextField',
          'RichText',
          'Switch',
        ].includes(component)
      )
        return null;
      return {
        properties: {
          ...current,
          opacity: typeof value === 'number' && Number.isFinite(value) ? (value as number) : 1,
        },
        update: 'appearance',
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
          'CheckBox',
          'Divider',
          'Slider',
          'Tabs',
          'TextField',
          'RichText',
          'Switch',
        ].includes(component)
      )
        return null;
      return {
        properties: {
          ...current,
          overflow: typeof value === 'string' && ['hidden', 'visible'].includes(value) ? (value as Overflow) : 'hidden',
        },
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
          'CheckBox',
          'Divider',
          'Slider',
          'Tabs',
          'TextField',
          'RichText',
          'Switch',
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
          'CheckBox',
          'Divider',
          'Slider',
          'Tabs',
          'TextField',
          'RichText',
          'Switch',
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
          'CheckBox',
          'Divider',
          'Slider',
          'Tabs',
          'TextField',
          'RichText',
          'Switch',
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
          'CheckBox',
          'Divider',
          'Slider',
          'Tabs',
          'TextField',
          'RichText',
          'Switch',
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
          'CheckBox',
          'Divider',
          'Slider',
          'Tabs',
          'TextField',
          'RichText',
          'Switch',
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
          'CheckBox',
          'Divider',
          'Slider',
          'Tabs',
          'TextField',
          'RichText',
          'Switch',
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
          'CheckBox',
          'Divider',
          'Slider',
          'Tabs',
          'TextField',
          'RichText',
          'Switch',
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
          'CheckBox',
          'Divider',
          'Slider',
          'Tabs',
          'TextField',
          'RichText',
          'Switch',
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
          'CheckBox',
          'Divider',
          'Slider',
          'Tabs',
          'TextField',
          'RichText',
          'Switch',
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
          'CheckBox',
          'Divider',
          'Slider',
          'Tabs',
          'TextField',
          'RichText',
          'Switch',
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
          'CheckBox',
          'Divider',
          'Slider',
          'Tabs',
          'TextField',
          'RichText',
          'Switch',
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
          'CheckBox',
          'Divider',
          'Slider',
          'Tabs',
          'TextField',
          'RichText',
          'Switch',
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
          'CheckBox',
          'Divider',
          'Slider',
          'Tabs',
          'TextField',
          'RichText',
          'Switch',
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
          'CheckBox',
          'Divider',
          'Slider',
          'Tabs',
          'TextField',
          'RichText',
          'Switch',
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
          'CheckBox',
          'Divider',
          'Slider',
          'Tabs',
          'TextField',
          'RichText',
          'Switch',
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
          'CheckBox',
          'Divider',
          'Slider',
          'Tabs',
          'TextField',
          'RichText',
          'Switch',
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
          'CheckBox',
          'Divider',
          'Slider',
          'Tabs',
          'TextField',
          'RichText',
          'Switch',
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
          'CheckBox',
          'Divider',
          'Slider',
          'Tabs',
          'TextField',
          'RichText',
          'Switch',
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
          'CheckBox',
          'Divider',
          'Slider',
          'Tabs',
          'TextField',
          'RichText',
          'Switch',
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
          'CheckBox',
          'Divider',
          'Slider',
          'Tabs',
          'TextField',
          'RichText',
          'Switch',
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
          'CheckBox',
          'Divider',
          'Slider',
          'Tabs',
          'TextField',
          'RichText',
          'Switch',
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
          'CheckBox',
          'Divider',
          'Slider',
          'Tabs',
          'TextField',
          'RichText',
          'Switch',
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
      if (!['Text', 'Button', 'TextField', 'RichText'].includes(component)) return null;
      return {
        properties: {
          ...current,
          fontSize: typeof value === 'number' && Number.isFinite(value) ? (value as number) : 15,
        },
        update: 'component',
      };
    case 'style:fontWeight':
      if (!['Text', 'Button', 'TextField', 'RichText'].includes(component)) return null;
      return {
        properties: {
          ...current,
          fontWeight: typeof value === 'number' && Number.isInteger(value) ? (value as number) : 400,
        },
        update: 'component',
      };
    case 'style:maxLines':
      if (!['Text', 'Button', 'RichText'].includes(component)) return null;
      return {
        properties: {
          ...current,
          maxLines: typeof value === 'number' && Number.isInteger(value) ? (value as number) : 0,
        },
        update: 'component',
      };
    case 'style:textAlign':
      if (!['Text', 'TextField', 'RichText'].includes(component)) return null;
      return {
        properties: {
          ...current,
          textAlign:
            typeof value === 'string' && ['left', 'center', 'right'].includes(value) ? (value as TextAlign) : 'left',
        },
        update: 'component',
      };
    case 'style:lineHeight':
      if (!['Text', 'RichText'].includes(component)) return null;
      return {
        properties: {
          ...current,
          lineHeight: typeof value === 'number' && Number.isFinite(value) ? (value as number) : 0,
        },
        update: 'component',
      };
    case 'style:letterSpacing':
      if (!['Text', 'TextField', 'RichText'].includes(component)) return null;
      return {
        properties: {
          ...current,
          letterSpacing: typeof value === 'number' && Number.isFinite(value) ? (value as number) : 0,
        },
        update: 'component',
      };
    case 'style:color':
      if (!['Text', 'Button', 'TextField', 'RichText'].includes(component)) return null;
      return {
        properties: { ...current, color: typeof value === 'string' ? (value as string) : '' },
        update: 'component',
      };
    case 'props:disabled':
      if (!['Button', 'CheckBox', 'Slider', 'TextField', 'Switch'].includes(component)) return null;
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
      if (!['Image', 'TextField'].includes(component)) return null;
      return {
        properties: { ...current, placeholder: typeof value === 'string' ? (value as string) : '' },
        update: 'component',
      };
    case 'props:description':
      if (!['Image', 'CheckBox', 'Slider', 'Switch'].includes(component)) return null;
      return {
        properties: { ...current, description: typeof value === 'string' ? (value as string) : '' },
        update: 'component',
      };
    case 'props:fit':
      if (!['Image'].includes(component)) return null;
      return {
        properties: {
          ...current,
          fit:
            typeof value === 'string' && ['fill', 'contain', 'cover', 'none', 'scaleDown'].includes(value)
              ? (value as ImageFit)
              : 'fill',
        },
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
    case 'props:scrollBarEnable':
      if (!['List', 'Scroll'].includes(component)) return null;
      return {
        properties: { ...current, scrollBarEnable: typeof value === 'boolean' ? (value as boolean) : true },
        update: 'component',
      };
    case 'props:orientation':
      if (!['List', 'Scroll'].includes(component)) return null;
      return {
        properties: {
          ...current,
          orientation:
            typeof value === 'string' && ['vertical', 'horizontal'].includes(value)
              ? (value as Orientation)
              : 'vertical',
        },
        update: 'component',
      };
    case 'props:spanCount':
      if (!['List'].includes(component)) return null;
      return {
        properties: {
          ...current,
          spanCount: typeof value === 'number' && Number.isInteger(value) ? (value as number) : 1,
        },
        update: 'component',
      };
    case 'props:label':
      if (!['CatalogBadge'].includes(component)) return null;
      return {
        properties: { ...current, label: typeof value === 'string' ? (value as string) : '' },
        update: 'component',
      };
    case 'props:checked':
      if (!['CheckBox', 'Switch'].includes(component)) return null;
      return {
        properties: { ...current, checked: typeof value === 'boolean' ? (value as boolean) : false },
        update: 'component',
      };
    case 'props:indeterminate':
      if (!['CheckBox'].includes(component)) return null;
      return {
        properties: { ...current, indeterminate: typeof value === 'boolean' ? (value as boolean) : false },
        update: 'component',
      };
    case 'props:shape':
      if (!['CheckBox'].includes(component)) return null;
      return {
        properties: {
          ...current,
          shape:
            typeof value === 'string' && ['circle', 'square'].includes(value) ? (value as CheckBoxShape) : 'circle',
        },
        update: 'component',
      };
    case 'props:changeAction':
      if (!['CheckBox', 'Slider', 'Tabs', 'Switch'].includes(component)) return null;
      return {
        properties: { ...current, changeAction: typeof value === 'string' ? (value as string) : '' },
        update: 'component',
      };
    case 'style:checkedColor':
      if (!['CheckBox'].includes(component)) return null;
      return {
        properties: { ...current, checkedColor: typeof value === 'string' ? (value as string) : '#3077F1' },
        update: 'component',
      };
    case 'style:uncheckedBorderColor':
      if (!['CheckBox'].includes(component)) return null;
      return {
        properties: { ...current, uncheckedBorderColor: typeof value === 'string' ? (value as string) : '#CCCCCC' },
        update: 'component',
      };
    case 'style:checkmarkColor':
      if (!['CheckBox'].includes(component)) return null;
      return {
        properties: { ...current, checkmarkColor: typeof value === 'string' ? (value as string) : '#FFFFFF' },
        update: 'component',
      };
    case 'style:disabledFillColor':
      if (!['CheckBox'].includes(component)) return null;
      return {
        properties: { ...current, disabledFillColor: typeof value === 'string' ? (value as string) : '#F2F2F2' },
        update: 'component',
      };
    case 'props:thickness':
      if (!['Divider'].includes(component)) return null;
      return {
        properties: {
          ...current,
          thickness: typeof value === 'number' && Number.isFinite(value) ? (value as number) : 1,
        },
        update: 'component',
      };
    case 'props:dividerColor':
      if (!['Divider'].includes(component)) return null;
      return {
        properties: { ...current, dividerColor: typeof value === 'string' ? (value as string) : '#E5E5E5' },
        update: 'componentAndAppearance',
      };
    case 'props:axis':
      if (!['Divider'].includes(component)) return null;
      return {
        properties: {
          ...current,
          axis:
            typeof value === 'string' && ['vertical', 'horizontal'].includes(value)
              ? (value as Orientation)
              : 'horizontal',
        },
        update: 'component',
      };
    case 'props:dividerOrientation':
      if (!['Divider'].includes(component)) return null;
      return {
        properties: {
          ...current,
          dividerOrientation:
            typeof value === 'string' && ['vertical', 'horizontal'].includes(value)
              ? (value as Orientation)
              : 'horizontal',
        },
        update: 'component',
      };
    case 'props:changeEndAction':
      if (!['Slider'].includes(component)) return null;
      return {
        properties: { ...current, changeEndAction: typeof value === 'string' ? (value as string) : '' },
        update: 'component',
      };
    case 'props:step':
      if (!['Slider'].includes(component)) return null;
      return { properties: { ...current, step: parseOptionalNumber(value) }, update: 'component' };
    case 'props:max':
      if (!['Slider'].includes(component)) return null;
      return {
        properties: { ...current, max: typeof value === 'number' && Number.isFinite(value) ? (value as number) : 100 },
        update: 'component',
      };
    case 'props:min':
      if (!['Slider'].includes(component)) return null;
      return {
        properties: { ...current, min: typeof value === 'number' && Number.isFinite(value) ? (value as number) : 0 },
        update: 'component',
      };
    case 'props:sliderValue':
      if (!['Slider'].includes(component)) return null;
      return {
        properties: {
          ...current,
          sliderValue: typeof value === 'number' && Number.isFinite(value) ? (value as number) : 0,
        },
        update: 'component',
      };
    case 'style:inactiveTrackColor':
      if (!['Slider'].includes(component)) return null;
      return {
        properties: { ...current, inactiveTrackColor: typeof value === 'string' ? (value as string) : '' },
        update: 'component',
      };
    case 'style:activeTrackColor':
      if (!['Slider'].includes(component)) return null;
      return {
        properties: { ...current, activeTrackColor: typeof value === 'string' ? (value as string) : '' },
        update: 'component',
      };
    case 'style:thumbColor':
      if (!['Slider', 'Switch'].includes(component)) return null;
      return {
        properties: { ...current, thumbColor: typeof value === 'string' ? (value as string) : '' },
        update: 'component',
      };
    case 'props:selectedIndex':
      if (!['Tabs'].includes(component)) return null;
      return {
        properties: {
          ...current,
          selectedIndex: typeof value === 'number' && Number.isInteger(value) ? (value as number) : 0,
        },
        update: 'component',
      };
    case 'props:titles':
      if (!['Tabs'].includes(component)) return null;
      return {
        properties: { ...current, titles: typeof value === 'string' ? (value as string) : '' },
        update: 'component',
      };
    case 'props:tabBarHeight':
      if (!['Tabs'].includes(component)) return null;
      return {
        properties: {
          ...current,
          tabBarHeight: typeof value === 'number' && Number.isFinite(value) ? (value as number) : 44,
        },
        update: 'component',
      };
    case 'style:indicatorColor':
      if (!['Tabs'].includes(component)) return null;
      return {
        properties: { ...current, indicatorColor: typeof value === 'string' ? (value as string) : '#FF2442' },
        update: 'component',
      };
    case 'style:activeTextColor':
      if (!['Tabs'].includes(component)) return null;
      return {
        properties: { ...current, activeTextColor: typeof value === 'string' ? (value as string) : '#1F2329' },
        update: 'component',
      };
    case 'style:inactiveTextColor':
      if (!['Tabs'].includes(component)) return null;
      return {
        properties: { ...current, inactiveTextColor: typeof value === 'string' ? (value as string) : '#8F959E' },
        update: 'component',
      };
    case 'props:value':
      if (!['TextField'].includes(component)) return null;
      return {
        properties: { ...current, value: typeof value === 'string' ? (value as string) : '' },
        update: 'component',
      };
    case 'props:readOnly':
      if (!['TextField'].includes(component)) return null;
      return {
        properties: { ...current, readOnly: typeof value === 'boolean' ? (value as boolean) : false },
        update: 'component',
      };
    case 'props:inputAction':
      if (!['TextField'].includes(component)) return null;
      return {
        properties: { ...current, inputAction: typeof value === 'string' ? (value as string) : '' },
        update: 'component',
      };
    case 'props:spans':
      if (!['RichText'].includes(component)) return null;
      return { properties: { ...current, spans: parseRichSpans(value) }, update: 'component' };
    case 'style:offColor':
      if (!['Switch'].includes(component)) return null;
      return {
        properties: { ...current, offColor: typeof value === 'string' ? (value as string) : '' },
        update: 'component',
      };
    case 'style:onColor':
      if (!['Switch'].includes(component)) return null;
      return {
        properties: { ...current, onColor: typeof value === 'string' ? (value as string) : '' },
        update: 'component',
      };
    default:
      return null;
  }
}
