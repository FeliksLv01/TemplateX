import type { Float64, Int32 } from './types';

/** @shouldExport true */
export interface TabsInputProps {
  selectedIndex: Int32;
  titles: string;
  tabBarHeight: Float64;
  changeAction: string;
}
