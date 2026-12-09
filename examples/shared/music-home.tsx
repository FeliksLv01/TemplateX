import { Button, Column, Image, List, Props, Row, Tabs, Text, View, event, set } from 'templatex';

interface Recording {
  title: string;
  subtitle: string;
  cover: string;
}
interface PlaylistEntry extends Recording {
  key: string;
  type: 'playlist';
}
interface TrackGroup {
  key: string;
  type: 'column';
  first: Recording;
  second: Recording;
  third: Recording;
}
type PlaylistSource = 'recommended' | 'focus' | 'weekend' | 'nightRadio' | 'indie' | 'driving' | 'live' | 'sunrise';
type TrackSource = 'fresh' | 'evening' | 'acoustic' | 'jazz' | 'charts';

type HeroRow = { key: string; type: 'hero' };
type PlayerRow = { key: string; type: 'player' };
type PlaylistRow = { key: string; type: 'playlistSection'; title: string; source: PlaylistSource };
type TrackRow = { key: string; type: 'trackSection'; title: string; source: TrackSource };
interface PlayerProps {
  selectedTitle: string;
  selectedSubtitle: string;
  selectedCover: string;
  playing: boolean;
}
interface MusicData extends PlayerProps, Record<PlaylistSource, PlaylistEntry[]>, Record<TrackSource, TrackGroup[]> {
  featured: Recording;
  activeTab: number;
  viewportHeight: number;
  discover: (HeroRow | PlayerRow | PlaylistRow | TrackRow)[];
  playlists: (PlayerRow | PlaylistRow)[];
  releases: (PlayerRow | TrackRow)[];
  radio: (PlayerRow | PlaylistRow | TrackRow)[];
}

function Playlist(props: { entry: Recording; selectedTitle: string }) {
  return (
    <View
      id="root"
      style={{
        width: 124,
        height: 166,
        padding: 0,
        gap: 7,
        borderRadius: 12,
        backgroundColor: props.entry.title === props.selectedTitle ? '#FFF1F0' : '#FFFFFF',
      }}
      onPress={set({
        selectedTitle: props.entry.title,
        selectedSubtitle: props.entry.subtitle,
        playing: true,
        selectedCover: props.entry.cover,
      })}
    >
      <Image
        id="cover"
        src={props.entry.cover}
        mode="aspectFill"
        description={props.entry.title}
        style={{
          width: 124,
          height: 124,
          borderRadius: 10,
          backgroundColor: '#F2F3F5',
          boxShadow: [[0, 2, 6, 0, 0, '#18191C18']],
        }}
      />
      <Text
        id="title"
        text={props.entry.title}
        style={{ fontSize: 13, height: 38, maxLines: 2, fontWeight: 600, color: '#1F2329' }}
      />
    </View>
  );
}

function Track(props: { entry: Recording; selectedTitle: string; playing: boolean }) {
  return (
    <Row
      id="root"
      style={{
        width: 298,
        height: 68,
        padding: 6,
        gap: 10,
        borderRadius: 12,
        backgroundColor: props.entry.title === props.selectedTitle ? '#FFF1F0' : '#FFFFFF',
      }}
      onPress={set({
        selectedTitle: props.entry.title,
        selectedSubtitle: props.entry.subtitle,
        playing: true,
        selectedCover: props.entry.cover,
      })}
    >
      <Image
        id="cover"
        src={props.entry.cover}
        mode="aspectFill"
        description={props.entry.title}
        style={{ width: 56, height: 56, borderRadius: 8, backgroundColor: '#F2F3F5' }}
      />
      <Column id="details" style={{ width: 0, flexGrow: 1, padding: 3, gap: 3 }}>
        <Text
          id="title"
          text={props.entry.title}
          style={{ fontSize: 14, height: 20, maxLines: 1, fontWeight: 600, color: '#1F2329' }}
        />
        <Text
          id="subtitle"
          text={props.entry.subtitle}
          style={{ fontSize: 12, height: 18, maxLines: 1, color: '#86909C' }}
        />
      </Column>
      <Text
        id="status"
        text={props.entry.title === props.selectedTitle && props.playing ? '播放中' : '▶'}
        style={{
          fontSize: 11,
          height: 42,
          maxLines: 1,
          fontWeight: 600,
          color: props.entry.title === props.selectedTitle && props.playing ? '#E03131' : '#B0B6BE',
          width: 42,
          lineHeight: 42,
          textAlign: 'right',
        }}
      />
    </Row>
  );
}

function TrackColumn(props: { column: TrackGroup; selectedTitle: string; playing: boolean }) {
  return (
    <Column id="column" style={{ width: 298, height: 216, gap: 6 }}>
      <Track id="first" entry={props.column.first} selectedTitle={props.selectedTitle} playing={props.playing} />
      <Track id="second" entry={props.column.second} selectedTitle={props.selectedTitle} playing={props.playing} />
      <Track id="third" entry={props.column.third} selectedTitle={props.selectedTitle} playing={props.playing} />
    </Column>
  );
}

function Hero(props: { featured: Recording }) {
  return (
    <View id="hero" style={{ height: 156, backgroundColor: '#243E40', borderRadius: 14, overflow: 'hidden' }}>
      <Image
        id="heroCover"
        src={props.featured.cover}
        description="林间峡谷的瀑布"
        mode="aspectFill"
        style={{ height: 156 }}
      />
      <View
        id="heroShade"
        style={{ position: 'absolute', top: 0, left: 0, right: 0, bottom: 0, backgroundColor: '#0A161D55' }}
      />
      <Text
        id="mixBadge"
        text="每日推荐 · DAILY MIX"
        style={{
          fontSize: 11,
          height: 22,
          maxLines: 1,
          fontWeight: 700,
          color: '#FFFFFF',
          position: 'absolute',
          left: 14,
          top: 12,
          width: 132,
          lineHeight: 22,
          textAlign: 'center',
          backgroundColor: '#182A30C0',
          borderRadius: 11,
        }}
      />
      <Text
        id="heroTitle"
        text={props.featured.title}
        style={{
          fontSize: 26,
          height: 36,
          maxLines: 1,
          fontWeight: 700,
          color: '#FFFFFF',
          position: 'absolute',
          left: 16,
          bottom: 31,
          right: 10,
        }}
      />
      <Text
        id="heroSubtitle"
        text={props.featured.subtitle}
        style={{
          fontSize: 12,
          height: 19,
          maxLines: 1,
          fontWeight: 500,
          color: '#FFFFFF',
          position: 'absolute',
          left: 17,
          bottom: 12,
          right: 96,
        }}
      />
      <Button
        id="heroPlay"
        text="立即播放"
        style={{
          position: 'absolute',
          bottom: 14,
          right: 12,
          width: 76,
          height: 30,
          borderRadius: 15,
          fontSize: 12,
          fontWeight: 700,
          color: '#FFFFFF',
          backgroundColor: '#E03131',
        }}
        onPress={set({
          selectedTitle: props.featured.title,
          selectedSubtitle: props.featured.subtitle,
          selectedCover: props.featured.cover,
          playing: true,
        })}
      />
    </View>
  );
}

function Player(props: PlayerProps) {
  return (
    <Row
      id="player"
      style={{
        padding: 11,
        gap: 10,
        backgroundColor: '#181A20',
        borderRadius: 14,
        height: 66,
        boxShadow: [[0, 2, 6, 0, 0, '#18191C18']],
      }}
    >
      <Image
        id="selectedCover"
        src={props.selectedCover}
        description={props.selectedTitle}
        mode="aspectFill"
        style={{ width: 44, height: 44, borderRadius: 8 }}
      />
      <Column id="metadata" style={{ width: 0, flexGrow: 1, gap: 2 }}>
        <Text
          id="selectedTitle"
          text={props.selectedTitle}
          style={{ fontSize: 16, height: 22, maxLines: 1, color: '#ffffff', fontWeight: 600 }}
        />
        <Text
          id="selectedSubtitle"
          text={props.selectedSubtitle}
          style={{ fontSize: 12, height: 18, maxLines: 1, color: '#9CA3AF' }}
        />
      </Column>
      <Button
        id="toggle"
        text={props.playing ? 'Pause' : 'Play'}
        style={{
          width: 52,
          height: 44,
          borderRadius: 22,
          backgroundColor: '#E03131',
          color: '#FFFFFF',
          fontSize: 13,
          fontWeight: 700,
        }}
        onPress={set({ playing: !props.playing })}
      />
    </Row>
  );
}

function PlaylistSection(props: { title: string; entries: PlaylistEntry[]; selectedTitle: string }) {
  return (
    <Column id="section" style={{ gap: 8, height: 200 }}>
      <Text
        id="heading"
        text={props.title}
        style={{ fontSize: 18, height: 26, maxLines: 1, fontWeight: 700, color: '#18191C' }}
      />
      <List
        id="items"
        items={props.entries}
        orientation="horizontal"
        scrollBarEnable={false}
        style={{ height: 166, gap: 12 }}
        cells={{ playlist: (item) => <Playlist entry={item} selectedTitle={props.selectedTitle} /> }}
      />
    </Column>
  );
}

function TrackSection(props: { title: string; entries: TrackGroup[]; selectedTitle: string; playing: boolean }) {
  return (
    <Column id="section" style={{ gap: 8, height: 252 }}>
      <Text
        id="heading"
        text={props.title}
        style={{ fontSize: 18, height: 26, maxLines: 1, fontWeight: 700, color: '#18191C' }}
      />
      <List
        id="items"
        items={props.entries}
        orientation="horizontal"
        scrollBarEnable={false}
        style={{ height: 218, gap: 8 }}
        cells={{
          column: (item) => <TrackColumn column={item} selectedTitle={props.selectedTitle} playing={props.playing} />,
        }}
      />
    </Column>
  );
}

export default function MusicHome({ data }: Props<MusicData>) {
  const pageStyle = { gap: 20, padding: 16, backgroundColor: '#FFFFFF' };
  return (
    <Tabs
      id="tabs"
      titles="推荐,歌单,新歌,电台"
      tabBarHeight={44}
      selectedIndex={data.activeTab}
      style={{
        height: data.viewportHeight,
        backgroundColor: '#FFFFFF',
        activeTextColor: '#18191C',
        inactiveTextColor: '#86909C',
        indicatorColor: '#E03131',
      }}
      onChange={set({ activeTab: event.payload.index })}
    >
      <List
        id="discover"
        items={data.discover}
        orientation="vertical"
        scrollBarEnable={false}
        style={pageStyle}
        cells={{
          hero: () => <Hero featured={data.featured} />,
          player: () => (
            <Player
              selectedTitle={data.selectedTitle}
              selectedSubtitle={data.selectedSubtitle}
              selectedCover={data.selectedCover}
              playing={data.playing}
            />
          ),
          playlistSection: (item) => (
            <PlaylistSection title={item.title} entries={data[item.source]} selectedTitle={data.selectedTitle} />
          ),
          trackSection: (item) => (
            <TrackSection
              title={item.title}
              entries={data[item.source]}
              selectedTitle={data.selectedTitle}
              playing={data.playing}
            />
          ),
        }}
      />
      <List
        id="playlists"
        items={data.playlists}
        orientation="vertical"
        scrollBarEnable={false}
        style={pageStyle}
        cells={{
          player: () => (
            <Player
              selectedTitle={data.selectedTitle}
              selectedSubtitle={data.selectedSubtitle}
              selectedCover={data.selectedCover}
              playing={data.playing}
            />
          ),
          playlistSection: (item) => (
            <PlaylistSection title={item.title} entries={data[item.source]} selectedTitle={data.selectedTitle} />
          ),
        }}
      />
      <List
        id="releases"
        items={data.releases}
        orientation="vertical"
        scrollBarEnable={false}
        style={pageStyle}
        cells={{
          player: () => (
            <Player
              selectedTitle={data.selectedTitle}
              selectedSubtitle={data.selectedSubtitle}
              selectedCover={data.selectedCover}
              playing={data.playing}
            />
          ),
          trackSection: (item) => (
            <TrackSection
              title={item.title}
              entries={data[item.source]}
              selectedTitle={data.selectedTitle}
              playing={data.playing}
            />
          ),
        }}
      />
      <List
        id="radio"
        items={data.radio}
        orientation="vertical"
        scrollBarEnable={false}
        style={pageStyle}
        cells={{
          player: () => (
            <Player
              selectedTitle={data.selectedTitle}
              selectedSubtitle={data.selectedSubtitle}
              selectedCover={data.selectedCover}
              playing={data.playing}
            />
          ),
          playlistSection: (item) => (
            <PlaylistSection title={item.title} entries={data[item.source]} selectedTitle={data.selectedTitle} />
          ),
          trackSection: (item) => (
            <TrackSection
              title={item.title}
              entries={data[item.source]}
              selectedTitle={data.selectedTitle}
              playing={data.playing}
            />
          ),
        }}
      />
    </Tabs>
  );
}
