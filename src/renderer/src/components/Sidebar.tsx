import { Home, PlusCircle, Edit, Settings } from 'lucide-react';
import { motion } from 'framer-motion';
import logo from '../assets/logo.png';

interface SidebarProps {
    activeView: 'home' | 'generate' | 'editor' | 'settings';
    setActiveView: (view: 'home' | 'generate' | 'editor' | 'settings') => void;
}

export const Sidebar = ({ activeView, setActiveView }: SidebarProps) => {
    return (
        <div className="w-64 flex-none backdrop-blur-xl border-r border-white/5 flex flex-col" style={{ background: 'var(--bg-panel)' }}>
            <div className="p-6">
                <div className="flex items-center gap-3 mb-8">
                    <motion.img
                        src={logo}
                        alt="Folder Manager Logo"
                        className="w-10 h-10 rounded-lg object-cover shadow-lg shadow-blue-600/20 cursor-pointer"
                        whileHover={{ scale: 1.05 }}
                        whileTap={{ scale: 0.95 }}
                    />
                    <div className="flex-1">
                        <h1 className="text-white font-bold text-xl tracking-tight leading-tight">Folder Manager</h1>
                        <p className="text-xs text-white/40 mt-0.5">by Javier Medina</p>
                    </div>
                </div>

                <nav className="space-y-1">
                    <motion.button
                        whileHover={{ x: 4, backgroundColor: 'rgba(255,255,255,0.05)' }}
                        whileTap={{ scale: 0.98 }}
                        onClick={() => setActiveView('home')}
                        className={`w-full flex items-center gap-3 px-4 py-2.5 rounded-lg transition-colors duration-200 group cursor-pointer ${activeView === 'home' ? 'bg-white/10 text-white' : 'text-white/60 hover:text-white'}`}
                    >
                        <Home size={18} className={activeView === 'home' ? 'text-blue-400' : 'text-white/40 group-hover:text-white/60'} />
                        <span className="text-sm font-medium">Inicio</span>
                    </motion.button>

                    <motion.button
                        whileHover={{ x: 4, backgroundColor: 'rgba(255,255,255,0.05)' }}
                        whileTap={{ scale: 0.98 }}
                        onClick={() => setActiveView('generate')}
                        className={`w-full flex items-center gap-3 px-4 py-2.5 rounded-lg transition-colors duration-200 group cursor-pointer ${activeView === 'generate' ? 'bg-white/10 text-white' : 'text-white/60 hover:text-white'}`}
                    >
                        <PlusCircle size={18} className={activeView === 'generate' ? 'text-blue-400' : 'text-white/40 group-hover:text-white/60'} />
                        <span className="text-sm font-medium">Generar Proyecto</span>
                    </motion.button>

                    <motion.button
                        whileHover={{ x: 4, backgroundColor: 'rgba(255,255,255,0.05)' }}
                        whileTap={{ scale: 0.98 }}
                        onClick={() => setActiveView('editor')}
                        className={`w-full flex items-center gap-3 px-4 py-2.5 rounded-lg transition-colors duration-200 group cursor-pointer ${activeView === 'editor' ? 'bg-white/10 text-white' : 'text-white/60 hover:text-white'}`}
                    >
                        <Edit size={18} className={activeView === 'editor' ? 'text-blue-400' : 'text-white/40 group-hover:text-white/60'} />
                        <span className="text-sm font-medium">Editor de Presets</span>
                    </motion.button>

                    <motion.button
                        whileHover={{ x: 4, backgroundColor: 'rgba(255,255,255,0.05)' }}
                        whileTap={{ scale: 0.98 }}
                        onClick={() => setActiveView('settings')}
                        className={`w-full flex items-center gap-3 px-4 py-2.5 rounded-lg transition-colors duration-200 group cursor-pointer ${activeView === 'settings' ? 'bg-white/10 text-white' : 'text-white/60 hover:text-white'}`}
                    >
                        <Settings size={18} className={activeView === 'settings' ? 'text-blue-400' : 'text-white/40 group-hover:text-white/60'} />
                        <span className="text-sm font-medium">Ajustes</span>
                    </motion.button>
                </nav>
            </div>
        </div>
    );
};
