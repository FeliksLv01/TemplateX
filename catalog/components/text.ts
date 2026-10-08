import type { TextContentProps } from '../shared/textContent';
import type { TextBaseStyle } from '../shared/textBase';
import type { TextDetailStyle } from '../shared/textDetail';
import type { BoxStyle } from '../shared/box';
import type { ContainerAppearanceStyle } from '../shared/containerAppearance';
import type { BorderStyle } from '../shared/border';
import type { ShadowStyle } from '../shared/shadow';

/** @shouldExport true */
export interface GeneratedTextProperties
  extends TextContentProps,
    TextBaseStyle,
    TextDetailStyle,
    BoxStyle,
    ContainerAppearanceStyle,
    BorderStyle,
    ShadowStyle {}
