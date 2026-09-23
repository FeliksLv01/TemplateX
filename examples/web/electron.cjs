const {app, BrowserWindow, ipcMain} = require('electron');
const path = require('node:path');
const fs = require('node:fs/promises');

const liveRequests = new Map();
const modelConfigPath = path.join(__dirname, 'local-model.json');
const skillPath = path.join(__dirname, '../skills/templatex-a2ui/SKILL.md');

async function modelConfig() {
  const config = JSON.parse(await fs.readFile(modelConfigPath, 'utf8'));
  if (!config.baseURL || !config.apiKey) throw new Error('Configure local-model.json before using AI Live');
  const baseURL = new URL(config.baseURL);
  if (!['http:', 'https:'].includes(baseURL.protocol)) throw new Error('Invalid model URL');
  const headers = {Authorization: `Bearer ${config.apiKey}`};
  let model = config.model;
  if (!model) {
    const response = await fetch(new URL('models', baseURL.href.replace(/\/?$/, '/')), {headers});
    if (!response.ok) throw new Error(`Model discovery failed (${response.status})`);
    const models = (await response.json()).data?.map(item => item.id) ?? [];
    if (models.length !== 1) throw new Error('Set model in local-model.json (auto-discovery requires exactly one model)');
    model = models[0];
  }
  return {baseURL, headers, model};
}

ipcMain.handle('templatex:a2ui:stream', async (event, request) => {
  const {requestId, messages} = request ?? {};
  if (typeof requestId !== 'string' || !/^[a-f0-9-]{36}$/.test(requestId) || !Array.isArray(messages) || messages.length > 24 ||
      messages.some(message => !['user', 'assistant'].includes(message?.role) || typeof message.content !== 'string' || message.content.length > 100000))
    throw new Error('Invalid AI request');
  const controller = new AbortController();
  liveRequests.set(requestId, controller);
  try {
    const {baseURL, headers, model} = await modelConfig();
    const skill = await fs.readFile(skillPath, 'utf8');
    const url = new URL('chat/completions', baseURL.href.replace(/\/?$/, '/'));
    const response = await fetch(url, {method:'POST', signal:controller.signal,
      headers:{...headers, 'Content-Type':'application/json'},
      body:JSON.stringify({model, stream:true, messages:[{role:'system', content:skill}, ...messages]})});
    if (!response.ok || !response.body) throw new Error(`Model request failed (${response.status})`);
    const reader = response.body.getReader();
    const decoder = new TextDecoder();
    let pending = '', content = '';
    const send = delta => {
      content += delta;
      if (content.length > 2 * 1024 * 1024) throw new Error('Model response exceeds 2 MiB');
      if (!event.sender.isDestroyed()) event.sender.send('templatex:a2ui:delta', {requestId, delta});
    };
    const consume = line => {
      if (!line.startsWith('data:')) return;
      const value = line.slice(5).trim();
      if (!value || value === '[DONE]') return;
      const chunk = JSON.parse(value);
      const delta = chunk.choices?.[0]?.delta?.content;
      if (typeof delta === 'string') send(delta);
    };
    while (true) {
      const {done, value} = await reader.read();
      if (done) break;
      pending += decoder.decode(value, {stream:true});
      let end;
      while ((end = pending.indexOf('\n')) >= 0) {
        consume(pending.slice(0, end).replace(/\r$/, ''));
        pending = pending.slice(end + 1);
      }
    }
    pending += decoder.decode();
    if (pending.trim()) consume(pending.trim());
    return {content, model};
  } finally { liveRequests.delete(requestId); }
});
ipcMain.on('templatex:a2ui:cancel', (_event, requestId) => liveRequests.get(requestId)?.abort());

app.whenReady().then(async () => {
  const window = new BrowserWindow({width: 1100, height: 920, backgroundColor:'#eef2ef', webPreferences:{contextIsolation:true, nodeIntegration:false, sandbox:true, preload:path.join(__dirname, 'preload.cjs')}});
  window.webContents.setWindowOpenHandler(() => ({action: 'deny'}));
  window.webContents.on('will-navigate', event => event.preventDefault());
  if (process.argv.includes('--dev')) await window.loadURL('http://127.0.0.1:4173');
  else await window.loadFile(path.join(__dirname, 'dist/index.html'));
});
app.on('window-all-closed', () => app.quit());
