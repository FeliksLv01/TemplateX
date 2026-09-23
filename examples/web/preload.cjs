const {contextBridge, ipcRenderer} = require('electron');

contextBridge.exposeInMainWorld('templatexModel', {
  stream(messages, onDelta) {
    const requestId = crypto.randomUUID();
    const listener = (_event, payload) => {if (payload?.requestId === requestId && typeof payload.delta === 'string') onDelta(payload.delta);};
    ipcRenderer.on('templatex:a2ui:delta', listener);
    const result = ipcRenderer.invoke('templatex:a2ui:stream', {requestId, messages})
      .finally(() => ipcRenderer.removeListener('templatex:a2ui:delta', listener));
    return {result, cancel:() => ipcRenderer.send('templatex:a2ui:cancel', requestId)};
  }
});
