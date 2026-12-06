import type { DividerInputProps } from '../shared/dividerInput';
import type { BoxStyle } from '../shared/box';
import type { ContainerAppearanceStyle } from '../shared/containerAppearance';
import type { BorderStyle } from '../shared/border';
import type { ShadowStyle } from '../shared/shadow';

/** @shouldExport true */
export interface GeneratedDividerProperties
  extends DividerInputProps,
    BoxStyle,
    ContainerAppearanceStyle,
    BorderStyle,
    ShadowStyle {}
