import type { Float64 } from './types';

/** @shouldExport true */
export interface SliderInputProps {
  value: Float64;
  min: Float64;
  max: Float64;
  step: Float64 | null;
  disabled: boolean;
  description: string;
  changeAction: string;
  changeEndAction: string;
}
