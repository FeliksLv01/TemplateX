import type { SliderInputProps } from '../shared/sliderInput';
import type { SliderAppearanceStyle } from '../shared/sliderAppearance';
import type { BoxStyle } from '../shared/box';
import type { ContainerAppearanceStyle } from '../shared/containerAppearance';
import type { BorderStyle } from '../shared/border';
import type { ShadowStyle } from '../shared/shadow';

/** @shouldExport true */
export interface GeneratedSliderProperties
  extends SliderInputProps,
    SliderAppearanceStyle,
    BoxStyle,
    ContainerAppearanceStyle,
    BorderStyle,
    ShadowStyle {}
