import type { ImageFit } from './types';

/** @shouldExport true */
export interface ImageInputProps {
  url: string;
  placeholder: string;
  description: string;
  fit: ImageFit;
  loadAction: string;
  errorAction: string;
}
