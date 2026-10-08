export type Float64 = number;
export type Int32 = number;
export type DocumentArray = unknown[];
export interface RadiusLength {
  value: number;
  percent: boolean;
}
export interface CornerRadius {
  horizontal: RadiusLength;
  vertical: RadiusLength;
}
export interface ShadowLayer {
  x: number;
  y: number;
  blur: number;
  spread: number;
  inset: boolean;
  color: string;
}
export type CornerRadii = CornerRadius[];
export type EdgeNumbers = Float64[];
export type EdgeStrings = string[];
export type ShadowLayers = ShadowLayer[];
