import type { Float64, Orientation } from './types';

/** @shouldExport true */
export interface DividerInputProps {
  axis: Orientation;
  orientation: Orientation;
  thickness: Float64;
  color: string;
}
