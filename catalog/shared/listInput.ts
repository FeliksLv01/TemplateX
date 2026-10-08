import type { DocumentArray } from './types';
import type { ListRenderProps } from './listRender';

/** @shouldExport true */
export interface ListInputProps extends ListRenderProps {
  items: DocumentArray;
}
