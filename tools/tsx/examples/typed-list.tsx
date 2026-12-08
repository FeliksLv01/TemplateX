import { Column, List, Props, Text } from 'templatex';

interface Entry {
  id: string;
  key: string;
  type: 'title';
  title: string;
}
function TitleCell(props: { title: string }) {
  return <Text text={props.title} style={{ height: 44 }} />;
}

export default function Directory({ data }: Props<{ rows: Entry[] }>) {
  return (
    <Column>
      <List
        id="directory"
        items={data.rows}
        style={{ height: 120 }}
        cells={{ title: (entry) => <TitleCell title={entry.title} /> }}
      />
      <List items={data.rows} style={{ height: 120 }}>
        {(item, index) => (
          <Column id="row" style={{ height: 48 }}>
            <Text text={item.title} style={{ fontWeight: index === 0 ? 700 : 400 }} />
          </Column>
        )}
      </List>
    </Column>
  );
}
