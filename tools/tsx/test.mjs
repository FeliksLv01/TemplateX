import assert from 'node:assert/strict';
import { execFileSync, spawnSync } from 'node:child_process';
import { mkdtempSync, readFileSync, rmSync, writeFileSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { join } from 'node:path';
import { compile } from './src/compiler.mjs';

const here = import.meta.dirname,
  temp = mkdtempSync(join(tmpdir(), 'templatex-test-'));
const cli = join(here, 'cli.mjs');
try {
  execFileSync(process.execPath, [join(here, 'generate-types.mjs'), '--check']);
  const checker = join(here, 'node_modules/.bin/tsc');
  assert.match(execFileSync(checker, ['--version'], { encoding: 'utf8' }), /7\.0\.2/);
  execFileSync(checker, ['--noEmit', '-p', here], { stdio: 'inherit' });
  const music = join(here, '../../examples/shared/music-home');
  const musicJSON = join(temp, 'music-home.template.json');
  const musicBinary = join(temp, 'music-home.txb');
  execFileSync(process.execPath, [cli, music + '.tsx', '-o', musicJSON, '--txb', musicBinary], { stdio: 'inherit' });
  assert.deepEqual(readFileSync(musicJSON), readFileSync(music + '.template.json'));
  assert.deepEqual(readFileSync(musicBinary), readFileSync(music + '.txb'));
  const templates = {};
  for (const name of ['card', 'typed-list', 'nested-events']) {
    const file = join(here, 'examples', name + '.tsx');
    const output = join(temp, name + '.json'),
      binary = join(temp, name + '.txb');
    execFileSync(process.execPath, [cli, file, '-o', output, '--txb', binary], { stdio: 'inherit' });
    const envelope = JSON.parse(readFileSync(output, 'utf8'));
    assert.deepEqual(envelope, compile(readFileSync(file, 'utf8'), file));
    const bytes = readFileSync(binary);
    assert.equal(bytes.subarray(0, 4).toString(), 'TXB1');
    assert.equal(bytes.readUInt32LE(12), bytes.length);
    templates[name] = envelope.template;
  }
  execFileSync('python3', [join(here, 'test-runtime.py'), temp], { stdio: 'inherit' });
  const { root, components } = templates.card;
  assert.deepEqual(root.style, { padding: 12, borderRadius: 8, gap: 8 });
  assert.deepEqual(components.InfoPair.props, { label: 'string', value: 'string' });
  assert.equal(components.InfoPair.root.children[0].props.text, '${props.label}');
  assert.deepEqual(root.children[0].children[1], {
    type: 'Component',
    component: 'InfoPair',
    id: 'price',
    props: { label: 'Price', value: '${concat("¥", data.price)}' },
  });
  assert.match(root.children[0].children[2].style.display, /data.level >= 3.*"flex" : "none"/);
  const [virtual, inline] = templates['typed-list'].root.children;
  assert.deepEqual(virtual.cells, { title: { component: 'TitleCell', props: { title: '${item.title}' } } });
  assert.equal(inline.template.children[0].style.fontWeight, '${((index == 0) ? 700 : 400)}');
  const survey = templates['nested-events'].root;
  assert.deepEqual(survey.events.press.capture, { action: 'set', params: { captured: true } });
  assert.equal(survey.children[1].events.press.stopPropagation, true);
  assert.equal(survey.children[0].events.input.params.draft, '${event.payload.value}');
  assert.match(survey.children[1].events.longPress.actions[0].when, /len\(data.draft\)/);

  const wrap = (body) => 'export default function Demo({ data }) {\n' + body + '\n}';
  for (const [bad, message] of [
    ['const ignored = useState(0);\nreturn <View/>;', 'Unsupported call useState'],
    ['return <Text text={fetch("x")} />;', 'Unsupported call fetch'],
    ['useEffect(() => {});\nreturn <View/>;', 'Unsupported statement'],
    ['for (;;) {}\nreturn <View/>;', 'ForStatement'],
    ['while (true) {}\nreturn <View/>;', 'WhileStatement'],
  ])
    assert.throws(() => compile(wrap(bad), 'bad.tsx'), new RegExp('bad.tsx:2:\\d+: .*' + message));
  assert.throws(
    () => compile('export default async function A(){return <Text text={await fetch("x")}/>}', 'async.tsx'),
    /async.tsx:1:\d+: .*synchronous/,
  );
  const expression = compile(
    wrap(
      'return <Column><Text id="n0" text={"\u0024{literal}"} /><Text text={data.rows?.[0]?.name ?? "N"} /></Column>;',
    ),
  ).template.root;
  assert.equal(expression.id, 'n1');
  assert.equal(expression.children[0].props.text, '$${literal}');
  assert.equal(expression.children[1].props.text, '${(data.rows?.[0]?.name ?? "N")}');
  const badFile = join(temp, 'negative.tsx');
  const prefix =
    "import { Props, Text } from 'templatex';\nexport default function Demo({ data }: Props<{ price: number; title: string }>) {\n";
  function reject(body, expected, args = []) {
    writeFileSync(badFile, prefix + body + '\n}');
    const r = spawnSync(process.execPath, [cli, badFile, '-o', join(temp, 'negative.json'), ...args], {
      encoding: 'utf8',
    });
    assert.equal(r.status, 1, r.stdout + r.stderr);
    assert.match(r.stdout + r.stderr, expected);
  }
  reject('return <Text txet={data.title} />;', /error TS.*txet/);
  reject('return <Text text={data.titel} />;', /error TS.*titel/);
  reject('return <Text style={{ fontSze: 18 }} />;', /error TS.*fontSze/);
  reject('return <Text text={`¥${data.price}`} />;', /must be strings/);
  reject('return <Text text={fetch("x")} />;', /negative\.tsx:3:\d+: Unsupported call fetch/, ['--no-typecheck']);

  // External native component declaration via .d.ts + --emit-manifest + TXB1 compilation.
  const externalDts = join(temp, 'native-components.d.ts');
  writeFileSync(
    externalDts,
    [
      "import type { BaseStyle, Element, EventConfig, GestureConfig } from 'templatex';",
      'export declare function VideoPlayer(props: {',
      '  id?: string;',
      '  src: string;',
      '  muted?: boolean;',
      '  style?: BaseStyle;',
      '  onEnded?: EventConfig;',
      '  onPress?: GestureConfig;',
      '  children?: Element;',
      '}): Element;',
    ].join('\n') + '\n',
  );
  const externalTsx = join(temp, 'video-card.tsx');
  writeFileSync(
    externalTsx,
    [
      "import { Props, Text, View, set } from 'templatex';",
      "import { VideoPlayer } from './native-components';",
      'export default function VideoCard({ data }: Props<{ url: string; muted: boolean; status: string }>) {',
      '  return (',
      '    <View id="root">',
      '      <VideoPlayer',
      '        id="player"',
      '        src={data.url}',
      '        muted={data.muted}',
      '        style={{ flexGrow: 1 }}',
      '        onEnded={set({ status: "done" })}',
      '      >',
      '        <Text id="overlay" text={data.status} />',
      '      </VideoPlayer>',
      '    </View>',
      '  );',
      '}',
    ].join('\n') + '\n',
  );
  const externalJson = join(temp, 'video-card.json');
  const externalTxb = join(temp, 'video-card.txb');
  const externalManifest = join(temp, 'video-card.manifest.json');
  execFileSync(
    process.execPath,
    [cli, externalTsx, '-o', externalJson, '--txb', externalTxb, '--emit-manifest', externalManifest],
    { stdio: 'inherit' },
  );
  const parsedExternal = JSON.parse(readFileSync(externalJson, 'utf8'));
  const playerNode = parsedExternal.template.root.children[0];
  assert.equal(playerNode.type, 'VideoPlayer');
  assert.equal(playerNode.props.src, '${data.url}');
  assert.equal(playerNode.events.ended.action, 'set');
  assert.equal(playerNode.children.length, 1);
  const manifests = JSON.parse(readFileSync(externalManifest, 'utf8'));
  assert.deepEqual(manifests, [
    { name: 'VideoPlayer', props: { src: 'string', muted: 'boolean' }, children: true, events: ['ended'] },
  ]);

  console.log('TSX examples, external .d.ts components, native binaries, lowering assertions and negative diagnostics passed.');
} finally {
  rmSync(temp, { recursive: true, force: true });
}
