import type { CheckBoxInputProps } from '../shared/checkBoxInput';
import type { CheckBoxAppearanceStyle } from '../shared/checkBoxAppearance';
import type { BoxStyle } from '../shared/box';
import type { ContainerAppearanceStyle } from '../shared/containerAppearance';
import type { BorderStyle } from '../shared/border';
import type { ShadowStyle } from '../shared/shadow';

/** @shouldExport true */
export interface GeneratedCheckBoxProperties
  extends CheckBoxInputProps,
    CheckBoxAppearanceStyle,
    BoxStyle,
    ContainerAppearanceStyle,
    BorderStyle,
    ShadowStyle {}
