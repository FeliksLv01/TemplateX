export type Float64 = number;
export type Int32 = number;
export type InputArray = unknown[];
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

export type RichSpan =
  | {
      type: 'text';
      text: string;
      color?: string;
      fontSize?: number;
      fontWeight?: number;
      italic?: boolean;
      underline?: boolean;
      strikethrough?: boolean;
      backgroundColor?: string;
      borderRadius?: number;
      action?: string;
    }
  | {
      type: 'image';
      url: string;
      width: number;
      height: number;
      align?: 'center' | 'baseline' | 'top' | 'bottom';
      marginLeft?: number;
      marginRight?: number;
      action?: string;
    };
export type RichSpans = RichSpan[];
