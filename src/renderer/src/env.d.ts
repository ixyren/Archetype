/// <reference types="vite/client" />

interface Window {
  electron: {
    ipcRenderer: {
      send(channel: string, ...args: any[]): void;
      on(channel: string, func: (...args: any[]) => void): void;
      once(channel: string, func: (...args: any[]) => void): void;
      // Add other methods if needed
    }
  }
  electronAPI: {
    selectFolder: () => Promise<string | null>
    openFolder: (path: string) => Promise<string>
    createStructure: (basePath: string, structure: any[]) => Promise<{ success: boolean; error?: string }>
    deleteFolder: (folderPath: string) => Promise<{ success: boolean; error?: string }>
    scanDirectory: (basePath: string) => Promise<{ success: boolean; error?: string; projects: any[] }>
    updateProjectStatusFile: (folderPath: string, status: string) => Promise<{ success: boolean; error?: string }>
  }
}
