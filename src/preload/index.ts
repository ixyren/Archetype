import { contextBridge, ipcRenderer } from 'electron'
import { electronAPI } from '@electron-toolkit/preload'

// Custom APIs for renderer
const api = {
  selectFolder: () => ipcRenderer.invoke('dialog:openDirectory'),
  openFolder: (path: string) => ipcRenderer.invoke('shell:openPath', path),
  createStructure: (basePath: string, structure: any[]) => ipcRenderer.invoke('fs:createStructure', basePath, structure),
  deleteFolder: (folderPath: string) => ipcRenderer.invoke('fs:deleteFolder', folderPath),
  scanDirectory: (basePath: string) => ipcRenderer.invoke('fs:scanDirectory', basePath),
  updateProjectStatusFile: (folderPath: string, status: string) => ipcRenderer.invoke('fs:updateProjectStatus', folderPath, status)
}

// Use `contextBridge` APIs to expose Electron APIs to
// renderer only if context isolation is enabled, otherwise
// just add to the DOM global.
if (process.contextIsolated) {
  try {
    contextBridge.exposeInMainWorld('electron', electronAPI)
    contextBridge.exposeInMainWorld('electronAPI', api)
  } catch (error) {
    console.error(error)
  }
} else {
  // @ts-ignore (define in dts)
  window.electron = electronAPI
  // @ts-ignore (define in dts)
  window.electronAPI = api
}
