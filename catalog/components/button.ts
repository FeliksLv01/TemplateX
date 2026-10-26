import type { TextContentProps } from '../shared/textContent';
import type { ButtonInputProps } from '../shared/buttonInput';
import type { TextColorStyle } from '../shared/textColor';
import type { TextBaseStyle } from '../shared/textBase';
import type { BoxStyle } from '../shared/box';
import type { ContainerAppearanceStyle } from '../shared/containerAppearance';
import type { BorderStyle } from '../shared/border';
import type { ShadowStyle } from '../shared/shadow';

/** @shouldExport true */
export interface GeneratedButtonProperties
  extends TextContentProps,
    ButtonInputProps,
    TextBaseStyle,
    TextColorStyle,
    BoxStyle,
    ContainerAppearanceStyle,
    BorderStyle,
    ShadowStyle {}
