import type { ListRenderProps } from '../shared/listRender';
import type { BoxStyle } from '../shared/box';
import type { ContainerAppearanceStyle } from '../shared/containerAppearance';
import type { BorderStyle } from '../shared/border';
import type { ShadowStyle } from '../shared/shadow';
import type { ListInputProps } from '../shared/listInput';

/** @shouldExport true */
export interface GeneratedListProperties
  extends ListRenderProps,
    BoxStyle,
    ContainerAppearanceStyle,
    BorderStyle,
    ShadowStyle {}
export interface ListProps extends ListInputProps {}
