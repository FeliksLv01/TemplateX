import type { TabsInputProps } from '../shared/tabsInput';
import type { TabsAppearanceStyle } from '../shared/tabsAppearance';
import type { BoxStyle } from '../shared/box';
import type { ContainerAppearanceStyle } from '../shared/containerAppearance';
import type { BorderStyle } from '../shared/border';
import type { ShadowStyle } from '../shared/shadow';

/** @shouldExport true */
export interface GeneratedTabsProperties
  extends TabsInputProps,
    TabsAppearanceStyle,
    BoxStyle,
    ContainerAppearanceStyle,
    BorderStyle,
    ShadowStyle {}
