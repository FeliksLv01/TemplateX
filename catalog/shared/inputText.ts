import type { Float64, Int32, TextAlign } from './types';

/** @shouldExport true */
export interface InputTextStyle {
  fontSize: Float64;
  fontWeight: Int32;
  color: string;
  textAlign: TextAlign;
  letterSpacing: Float64;
}
