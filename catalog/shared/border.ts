import type { Float64, CornerRadius, CornerRadii, EdgeNumbers, EdgeStrings } from './types';

/** @shouldExport true */
export interface BorderStyle {
  borderRadius: CornerRadii | null;
  borderTopLeftRadius: CornerRadius | null;
  borderTopRightRadius: CornerRadius | null;
  borderBottomRightRadius: CornerRadius | null;
  borderBottomLeftRadius: CornerRadius | null;
  borderWidth: EdgeNumbers | null;
  borderTopWidth: Float64 | null;
  borderRightWidth: Float64 | null;
  borderBottomWidth: Float64 | null;
  borderLeftWidth: Float64 | null;
  borderColor: EdgeStrings | null;
  borderTopColor: string | null;
  borderRightColor: string | null;
  borderBottomColor: string | null;
  borderLeftColor: string | null;
  borderStyle: EdgeStrings | null;
  borderTopStyle: string | null;
  borderRightStyle: string | null;
  borderBottomStyle: string | null;
  borderLeftStyle: string | null;
}
