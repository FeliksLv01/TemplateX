import type { BadgeInputProps } from '../shared/badgeInput';
import type { BoxStyle } from '../shared/box';
import type { ContainerAppearanceStyle } from '../shared/containerAppearance';
import type { BorderStyle } from '../shared/border';
import type { ShadowStyle } from '../shared/shadow';

/** @shouldExport true */
export interface GeneratedCatalogBadgeProperties
  extends BadgeInputProps,
    BoxStyle,
    ContainerAppearanceStyle,
    BorderStyle,
    ShadowStyle {}

/**
 * @shouldExport true
 * @catalogProps true
 */
export interface CatalogBadgeProps extends BadgeInputProps {}
