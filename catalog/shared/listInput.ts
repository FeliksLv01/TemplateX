import type { InputArray } from './types';
import type { ListRenderProps } from './listRender';

/** @shouldExport true */
export interface ListInputProps extends ListRenderProps {
  items: InputArray;
}
