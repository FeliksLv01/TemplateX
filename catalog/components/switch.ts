import type { SwitchInputProps } from '../shared/switchInput';
import type { SwitchAppearanceStyle } from '../shared/switchAppearance';
import type { BoxStyle } from '../shared/box';
import type { ContainerAppearanceStyle } from '../shared/containerAppearance';
import type { BorderStyle } from '../shared/border';
import type { ShadowStyle } from '../shared/shadow';

/** @shouldExport true */
export interface GeneratedSwitchProperties
  extends SwitchInputProps,
    SwitchAppearanceStyle,
    BoxStyle,
    ContainerAppearanceStyle,
    BorderStyle,
    ShadowStyle {}
