import type { Int32, Orientation } from './types';

/** @shouldExport true */
export interface ListRenderProps {
  orientation: Orientation;
  scrollBarEnable: boolean;
  spanCount: Int32;
}
