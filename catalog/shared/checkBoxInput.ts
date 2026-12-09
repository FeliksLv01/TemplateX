import type { CheckBoxShape } from './types';

/** @shouldExport true */
export interface CheckBoxInputProps {
  checked: boolean;
  indeterminate: boolean;
  disabled: boolean;
  shape: CheckBoxShape;
  description: string;
  changeAction: string;
}
