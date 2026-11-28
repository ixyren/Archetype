import { Minus, Square, X } from 'lucide-react';

export const TitleBar = () => {
    const handleMinimize = () => window.electron.ipcRenderer.send('minimize-window');
    const handleMaximize = () => window.electron.ipcRenderer.send('maximize-window');
    const handleClose = () => window.electron.ipcRenderer.send('close-window');

    return (
        <header className="h-10 flex-none flex items-center justify-between bg-black/20 backdrop-blur-md border-b border-white/5 select-none z-50 app-drag-region">
            {/* Window Title / Logo Area */}
            <div className="px-4 flex items-center gap-2">
                <span className="text-xs font-medium text-white/50 tracking-wider uppercase">Folder Manager</span>
            </div>

            {/* Window Controls */}
            <div className="flex h-full no-drag">
                <button
                    onClick={handleMinimize}
                    className="w-12 h-full flex items-center justify-center text-white/50 hover:bg-white/5 hover:text-white transition-colors"
                >
                    <Minus size={14} />
                </button>
                <button
                    onClick={handleMaximize}
                    className="w-12 h-full flex items-center justify-center text-white/50 hover:bg-white/5 hover:text-white transition-colors"
                >
                    <Square size={12} />
                </button>
                <button
                    onClick={handleClose}
                    className="w-12 h-full flex items-center justify-center text-white/50 hover:bg-red-500 hover:text-white transition-colors"
                >
                    <X size={14} />
                </button>
            </div>
        </header>
    );
};
