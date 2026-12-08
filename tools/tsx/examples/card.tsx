import { Card as CardView, Column, Props, Row, Text } from 'templatex';

interface CardData {
  title: string;
  price: string;
  level: number;
}
type Pair = { label: string; value: string };
const baseStyle = { padding: 12, borderRadius: 8 } as const;

function InfoPair({ label, value }: Pair) {
  return (
    <Row>
      <Text text={label} />
      <Text text={value} />
    </Row>
  );
}

export default function Card({ data, theme }: Props<CardData>) {
  const isVip = data.level >= 3;
  return (
    <CardView style={{ ...baseStyle, gap: 8 }}>
      <Column>
        <Text id="title" text={data.title} style={{ fontSize: 18, color: theme.color.textTitle }} />
        <InfoPair id="price" label="Price" value={`¥${data.price}`} />
        {isVip && (
          <Column>
            <Text text="Member price available" />
          </Column>
        )}
      </Column>
    </CardView>
  );
}
