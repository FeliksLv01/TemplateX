import { Button, Column, Props, TextField, event, set } from 'templatex';

export default function Survey({ data }: Props<{ draft: string }>) {
  return (
    <Column onPressCapture={set({ captured: true })} onPress={set({ observed: true })}>
      <TextField value={data.draft} onInput={set({ draft: event.payload.value })} />
      <Button
        text="Save"
        onPress={{ action: 'set', params: { saved: true }, stopPropagation: true }}
        onLongPress={{ actions: [{ type: 'inspect', params: { draft: data.draft }, when: data.draft.length > 0 }] }}
      />
    </Column>
  );
}
