import type { Float64, Overflow } from './types';

/** @shouldExport true */
export interface BoxStyle {
  padding: Float64;
  gap: Float64;
  overflow: Overflow;
  position: string;
  top: Float64 | null;
  right: Float64 | null;
  bottom: Float64 | null;
  left: Float64 | null;
  opacity: Float64;
  display: string;
}
