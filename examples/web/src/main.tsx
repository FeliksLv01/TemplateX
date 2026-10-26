import { toggleExampleTheme, toggleExampleFontSize } from './example-theme';
import themeTemplate from '../../shared/theme.json';
import { useCallback, useEffect, useRef, useState, type ComponentType } from 'react';
import { createRoot } from 'react-dom/client';
import { createEngine, ComponentRegistry, type Engine, type FrameNode, type NodeStore } from './engine';
import { DOMRenderer } from '../../../platform/web/react_renderer';
import template from '../../shared/card.json';
import checkBoxTemplate from '../../shared/check-box.json';
import textFieldTemplate from '../../shared/text-field.json';
import imageTemplate from '../../shared/view-text-image.json';
import nestedEventsTemplate from '../../shared/nested-events.json';
import roundedCardTemplate from '../../shared/rounded-card.json';
import borderRadiusTemplate from '../../shared/border-radius.json';
import shadowLayersTemplate from '../../shared/shadow-layers.json';
import listStressTemplate from '../../shared/list-stress.json';
import scrollTemplate from '../../shared/scroll.json';
import typedListTemplate from '../../shared/typed-list.json';
import virtualListTemplate from '../../shared/virtual-list.json';
import richListTemplate from '../../shared/rich-list.json';
import horizontalListTemplate from '../../shared/horizontal-list.json';
import a2uiDemo from '../../shared/a2ui-demo.json';
import { A2UIJsonlFramer } from './a2ui-jsonl';
import '../style.css';
import '../../../platform/web/card.css';

const customComponents = new ComponentRegistry<ComponentType<{ node: FrameNode }>>();
type ModelMessage = { role: 'user' | 'assistant'; content: string };
declare global {
  interface Window {
    templatexModel?: {
      stream: (
        messages: ModelMessage[],
        onDelta: (delta: string) => void,
      ) => { result: Promise<{ content: string; model: string }>; cancel: () => void };
    };
  }
}

function App() {
  const roundedDemo = new URLSearchParams(location.search).has('rounded');
  const borderDemo = new URLSearchParams(location.search).has('border');
  const shadowDemo = new URLSearchParams(location.search).has('shadow');
  const engine = useRef<Engine | null>(null);
  const [store, setStore] = useState<NodeStore | null>(null);
  const [nodeCount, setNodeCount] = useState(0);
  const [width, setWidth] = useState(390);
  const [viewport, setViewport] = useState(window.innerWidth);
  const [error, setError] = useState('');
  const [mode, setMode] = useState<'dsl' | 'a2ui' | 'live'>('dsl');
  const modeRef = useRef<'dsl' | 'a2ui' | 'live'>('dsl');
  const [eventLog, setEventLog] = useState('');
  const a2uiClicks = useRef(0);
  const a2uiStarted = useRef(false);
  const a2uiTemplate = useRef('');
  const a2uiData = useRef<Record<string, unknown> | null>(null);
  const liveMessages = useRef<ModelMessage[]>([]);
  const liveSurface = useRef('');
  const liveCancel = useRef<(() => void) | null>(null);
  const [livePrompt, setLivePrompt] = useState('做一个今天待办的交互界面，包含列表、说明文字和一个刷新按钮');
  const [liveText, setLiveText] = useState('');
  const [liveBusy, setLiveBusy] = useState(false);
  const actualWidth = Math.max(160, Math.min(width, viewport - 32));
  const widthRef = useRef(actualWidth);
  widthRef.current = actualWidth;
  const refresh = () => {
    engine.current?.resize(widthRef.current);
  };
  useEffect(() => {
    let disposed = false;
    createEngine((value) => {
      setStore(value);
      setNodeCount(value.size);
    }, setError)
      .then((instance) => {
        if (disposed) {
          instance.dispose();
          return;
        }
        engine.current = instance;
        const query = new URLSearchParams(location.search);
        instance.load(
          query.has('check-box')
            ? checkBoxTemplate
            : query.has('text-field')
              ? textFieldTemplate
              : query.has('theme')
                ? themeTemplate
                : query.has('list-stress')
                  ? listStressTemplate
                  : query.has('scroll')
                    ? scrollTemplate
                    : query.has('rich-list')
                      ? richListTemplate
                      : query.has('horizontal-list')
                        ? horizontalListTemplate
                        : query.has('virtual-list')
                          ? virtualListTemplate
                          : query.has('typed-list')
                            ? typedListTemplate
                            : query.has('events')
                              ? nestedEventsTemplate
                              : query.has('images')
                                ? imageTemplate
                                : borderDemo
                                  ? borderRadiusTemplate
                                  : shadowDemo
                                    ? shadowLayersTemplate
                                    : roundedDemo
                                      ? roundedCardTemplate
                                      : template,
          widthRef.current,
        );
        document.fonts.ready.then(() => {
          if (!disposed) refresh();
        });
      })
      .catch((e) => setError(String(e)));
    return () => {
      disposed = true;
      engine.current?.dispose();
      engine.current = null;
    };
  }, []);
  useEffect(() => {
    try {
      refresh();
    } catch (e) {
      setError(String(e));
    }
  }, [actualWidth]);
  useEffect(() => {
    const changed = () => {
      try {
        refresh();
      } catch (e) {
        setError(String(e));
      }
    };
    document.fonts.addEventListener('loadingdone', changed);
    return () => document.fonts.removeEventListener('loadingdone', changed);
  }, []);
  useEffect(() => {
    const resize = () => setViewport(window.innerWidth);
    window.addEventListener('resize', resize);
    return () => window.removeEventListener('resize', resize);
  }, []);
  const applyA2UI = (messages: unknown[]) => {
    const instance = engine.current;
    if (!instance) return;
    for (const message of messages) {
      const result = instance.applyA2UI(message);
      if (result.document) {
        const document = result.document as { template: unknown; data: Record<string, unknown> };
        const structure = JSON.stringify(document.template);
        const canPatch =
          a2uiTemplate.current === structure &&
          a2uiData.current &&
          Object.keys(a2uiData.current).every((key) => Object.hasOwn(document.data, key));
        if (canPatch) instance.updateData(document.data);
        else instance.load(document, widthRef.current);
        a2uiTemplate.current = structure;
        a2uiData.current = document.data;
      }
      if (result.deleted) {
        a2uiTemplate.current = '';
        a2uiData.current = null;
        setStore(null);
      }
    }
  };
  const deliverA2UIJsonl = (messages: unknown[]) => {
    const framer = new A2UIJsonlFramer();
    const jsonl = messages.map((message) => JSON.stringify(message)).join('\n') + '\n';
    for (let offset = 0; offset < jsonl.length; offset += 19)
      framer.pushDelta(jsonl.slice(offset, offset + 19), (message) => applyA2UI([message]));
    framer.finish((message) => applyA2UI([message]));
  };
  const runLive = async (request: string, fresh = false) => {
    if (!window.templatexModel || liveCancel.current) return;
    try {
      setError('');
      setLiveText('');
      setLiveBusy(true);
      if (fresh) {
        if (liveSurface.current) applyA2UI([{ version: 'v0.9.1', deleteSurface: { surfaceId: liveSurface.current } }]);
        liveSurface.current = '';
        liveMessages.current = [];
      }
      const messages = [...liveMessages.current, { role: 'user' as const, content: request }];
      const framer = new A2UIJsonlFramer();
      const consume = (message: Record<string, unknown>) => {
        if (message.type === 'text' && typeof message.text === 'string') {
          setLiveText((value) => value + message.text + '\n');
          return;
        }
        const created = (message.createSurface as { surfaceId?: string } | undefined)?.surfaceId;
        if (created) liveSurface.current = created;
        applyA2UI([message]);
      };
      let streamError: Error | null = null;
      const requestHandle = window.templatexModel.stream(messages, (delta) => {
        if (streamError) return;
        try {
          framer.pushDelta(delta, consume);
        } catch (failure) {
          streamError = failure instanceof Error ? failure : new Error(String(failure));
          requestHandle.cancel();
        }
      });
      liveCancel.current = requestHandle.cancel;
      const result = await requestHandle.result;
      if (streamError) throw streamError;
      framer.finish(consume);
      liveMessages.current = [...messages, { role: 'assistant', content: result.content }];
      setEventLog(`模型 ${result.model} · 响应已完成`);
    } catch (failure) {
      setError(String(failure));
    } finally {
      liveCancel.current = null;
      setLiveBusy(false);
    }
  };
  const switchMode = (next: 'dsl' | 'a2ui' | 'live') => {
    try {
      if (!engine.current) return;
      liveCancel.current?.();
      modeRef.current = next;
      setMode(next);
      setEventLog('');
      setError('');
      a2uiClicks.current = 0;
      if (next === 'a2ui') {
        if (liveSurface.current) applyA2UI([{ version: 'v0.9.1', deleteSurface: { surfaceId: liveSurface.current } }]);
        liveSurface.current = '';
        liveMessages.current = [];
        if (a2uiStarted.current) applyA2UI([{ version: 'v0.9.1', deleteSurface: { surfaceId: a2uiDemo.surfaceId } }]);
        deliverA2UIJsonl(a2uiDemo.initial);
        a2uiStarted.current = true;
      } else if (next === 'live') {
        if (a2uiStarted.current) applyA2UI([{ version: 'v0.9.1', deleteSurface: { surfaceId: a2uiDemo.surfaceId } }]);
        a2uiStarted.current = false;
        setStore(null);
        setLiveText('');
      } else engine.current.load(template, widthRef.current);
    } catch (e) {
      setError(String(e));
    }
  };
  const act = useCallback((id?: string, payload?: unknown) => {
    try {
      if (modeRef.current === 'live') {
        if (!id) {
          void runLive(livePrompt, true);
          return;
        }
        const event = engine.current?.a2uiEvent(id);
        if (!event) throw new Error('No A2UI action for button');
        setEventLog(`action · ${event.action.name}`);
        void runLive(`用户触发了此 A2UI userAction。请基于当前 Surface 仅输出更新消息：${JSON.stringify(event)}`);
        return;
      }
      if (modeRef.current === 'a2ui') {
        if (!id) {
          switchMode('a2ui');
          return;
        }
        const event = engine.current?.a2uiEvent(id);
        if (!event || event.action.name !== 'advance') throw new Error('Unexpected A2UI event');
        setEventLog(`action · ${event.action.name} · previousClicks=${event.action.context.previousClicks}`);
        const next = ++a2uiClicks.current;
        const surfaceId = a2uiDemo.surfaceId;
        deliverA2UIJsonl([
          { version: 'v0.9.1', updateDataModel: { surfaceId, path: '/title', value: `Agent 已更新 ${next} 次` } },
          {
            version: 'v0.9.1',
            updateDataModel: { surfaceId, path: '/status', value: '数据变化通过 updateDataModel 下发' },
          },
          { version: 'v0.9.1', updateDataModel: { surfaceId, path: '/clicks', value: next } },
          {
            version: 'v0.9.1',
            updateDataModel: { surfaceId, path: '/items/1/title', value: `第 ${next} 次点击后的待办` },
          },
        ]);
      } else if (id) engine.current?.dispatch(id, payload);
      else
        engine.current?.load(
          new URLSearchParams(location.search).has('text-field') ? textFieldTemplate : template,
          widthRef.current,
        );
      setError('');
    } catch (e) {
      setError(String(e));
    }
  }, []);
  return (
    <>
      <header>
        <span className="brand">
          T<span>×</span>
        </span>
        <span>
          TemplateX <small>ENGINE LAB / 001</small>
        </span>
        <span className="live">● REACT · CSS FLEX · TYPESCRIPT</span>
      </header>
      <main>
        <section className="intro">
          <p className="kicker">ONE TEMPLATE. EVERY SCREEN.</p>
          <h1>
            {mode === 'dsl' ? (
              <>
                一张卡片，
                <br />
                四端同频。
              </>
            ) : (
              <>
                A2UI 消息，
                <br />
                驱动原生语义。
              </>
            )}
          </h1>
          <p>
            {mode === 'live' ? (
              'Electron 主进程连接真实模型；宿主接收流并组帧，完整 A2UI 消息进入 TypeScript 运行时。'
            ) : mode === 'a2ui' ? (
              '固定 A2UI 消息样例与本地模拟 Agent 响应，用于离线回归。'
            ) : (
              <>
                JSON 定义内容，TypeScript 处理数据，
                <br />
                浏览器 Flexbox 计算布局。点击，看看变化。
              </>
            )}
          </p>
          <div className="mode-switch">
            <a href="?theme">主题色与字号</a>
            {new URLSearchParams(location.search).has('theme') && (
              <>
                <button id="theme-toggle" onClick={toggleExampleTheme}>
                  深浅色
                </button>
                <button id="font-toggle" onClick={toggleExampleFontSize}>
                  字号
                </button>
              </>
            )}
            <button id="mode-dsl" aria-pressed={mode === 'dsl'} onClick={() => switchMode('dsl')}>
              DSL 示例
            </button>
            <button id="mode-a2ui" aria-pressed={mode === 'a2ui'} onClick={() => switchMode('a2ui')}>
              固定样例
            </button>
            {window.templatexModel && (
              <button id="mode-live" aria-pressed={mode === 'live'} onClick={() => switchMode('live')}>
                AI 实时
              </button>
            )}
          </div>
          {mode === 'live' && (
            <div className="live-input">
              <textarea
                id="live-prompt"
                value={livePrompt}
                onChange={(e) => setLivePrompt(e.target.value)}
                disabled={liveBusy}
                aria-label="界面需求"
              />
              <button
                id="live-send"
                disabled={liveBusy || !livePrompt.trim()}
                onClick={() => void runLive(livePrompt, true)}
              >
                {liveBusy ? '生成中…' : '生成界面 ↗'}
              </button>
              <p id="live-text" aria-live="polite">
                {liveText}
              </p>
            </div>
          )}
          <div className="chips">
            {['iOS', 'Android', 'Electron', 'Web'].map((x) => (
              <span key={x}>{x}</span>
            ))}
          </div>
          <label htmlFor="size">
            预览宽度 <output>{actualWidth}</output> px
          </label>
          <input
            id="size"
            type="range"
            min="320"
            max="520"
            value={width}
            onChange={(e) => setWidth(Number(e.target.value))}
          />
          <button id="reset" disabled={mode === 'live' ? liveBusy : !store} onClick={() => act()}>
            {mode === 'live' ? '重新生成 ↗' : mode === 'a2ui' ? '重置 Surface ↗' : '重置卡片 ↗'}
          </button>
          <p id="diagnostic" role="status">
            {error || (store ? '引擎已就绪 · 增量渲染' : '正在加载引擎…')}
          </p>
          {mode !== 'dsl' && (
            <p id="a2ui-event" role="status">
              {eventLog || '等待 userAction…'}
            </p>
          )}
          <small>
            {mode === 'live'
              ? '真实模型请求；密钥只在 Electron 主进程读取。'
              : mode === 'a2ui'
                ? '本地固定样例，无网络请求。'
                : '刷新使用本地模拟数据，无网络请求。'}
          </small>
        </section>
        <section className="preview">
          <div className="caption">
            {mode === 'a2ui' ? 'A2UI LIVE PREVIEW' : 'LIVE PREVIEW'} <span>INCREMENTAL</span>
          </div>
          <div
            id="card"
            aria-label="TemplateX 预览"
            style={{
              width: actualWidth,
              ...(roundedDemo || borderDemo || shadowDemo
                ? { background: 'transparent', boxShadow: 'none', overflow: 'visible' }
                : {}),
            }}
          >
            {store && (
              <DOMRenderer
                store={store}
                registry={customComponents}
                onAction={act}
                onListWindow={(id, first, count) => engine.current?.setListWindow(id, first, count)}
                a2ui={mode !== 'dsl'}
                onError={(failure) => {
                  engine.current?.dispose();
                  setError(String(failure));
                }}
              />
            )}
          </div>
          <div id="metrics">{store && nodeCount + ' nodes · ' + actualWidth + ' px · React + Vite'}</div>
        </section>
      </main>
    </>
  );
}
createRoot(document.getElementById('root')!).render(<App />);
