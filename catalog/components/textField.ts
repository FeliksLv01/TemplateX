import type { TextFieldInputProps } from '../shared/textFieldInput';
import type { InputTextStyle } from '../shared/inputText';
import type { BoxStyle } from '../shared/box';
import type { ContainerAppearanceStyle } from '../shared/containerAppearance';
import type { BorderStyle } from '../shared/border';
import type { ShadowStyle } from '../shared/shadow';

/** @shouldExport true */
export interface GeneratedTextFieldProperties
  extends TextFieldInputProps,
    InputTextStyle,
    BoxStyle,
    ContainerAppearanceStyle,
    BorderStyle,
    ShadowStyle {}
