import { useState, useRef } from 'react';
import { motion, AnimatePresence } from 'framer-motion';
import { Clock, CheckCircle, XCircle, FileText, FolderOpen, Trash2, ChevronDown } from 'lucide-react';
import { Project } from '../types';
import { usePreferences } from '../contexts/PreferencesContext';

interface ProjectCardProps {
    project: Project;
    onUpdateStatus: (path: string, newStatus: Project['status']) => void;
    onDelete: (project: Project) => void;
    onOpen: (path: string) => void;
    style?: React.CSSProperties; // Added style prop for grid layout
}

// --- Helper Functions ---

const getStatusIcon = (status: Project['status']) => {
    switch (status) {
        case 'pending': return <Clock size={16} className="text-yellow-400" />;
        case 'completed': return <CheckCircle size={16} className="text-green-400" />;
        case 'failed': return <XCircle size={16} className="text-red-400" />;
        case 'document': return <FileText size={16} className="text-blue-400" />;
    }
};

const getStatusLabel = (status: Project['status']) => {
    switch (status) {
        case 'pending': return 'Pendiente';
        case 'completed': return 'Completo';
        case 'failed': return 'Fallido';
        case 'document': return 'Documento';
    }
};

const getStatusColor = (status: Project['status']) => {
    switch (status) {
        case 'pending': return 'bg-yellow-500/10 border-yellow-500/20 text-yellow-400';
        case 'completed': return 'bg-green-500/10 border-green-500/20 text-green-400';
        case 'failed': return 'bg-red-500/10 border-red-500/20 text-red-400';
        case 'document': return 'bg-blue-500/10 border-blue-500/20 text-blue-400';
    }
};

const statusOptions: Array<{ value: Project['status']; label: string; icon: React.ReactElement }> = [
    { value: 'pending', label: 'Pendiente', icon: <Clock size={16} className="text-yellow-400" /> },
    { value: 'completed', label: 'Completo', icon: <CheckCircle size={16} className="text-green-400" /> },
    { value: 'failed', label: 'Fallido', icon: <XCircle size={16} className="text-red-400" /> },
    { value: 'document', label: 'Documento', icon: <FileText size={16} className="text-blue-400" /> }
];

export const ProjectCard = ({ project, onUpdateStatus, onDelete, onOpen }: ProjectCardProps) => {
    const [isMenuOpen, setIsMenuOpen] = useState(false);
    const [openUpwards, setOpenUpwards] = useState(false);
    const buttonRef = useRef<HTMLButtonElement>(null);

    const handleMenuToggle = (e: React.MouseEvent) => {
        e.stopPropagation();

        if (!isMenuOpen && buttonRef.current) {
            const rect = buttonRef.current.getBoundingClientRect();
            const spaceBelow = window.innerHeight - rect.bottom;
            // Si hay menos de 220px abajo, abre hacia arriba
            setOpenUpwards(spaceBelow < 220);
        }

        setIsMenuOpen(!isMenuOpen);
    };

    const handleStatusClick = (e: React.MouseEvent, status: Project['status']) => {
        e.stopPropagation();
        onUpdateStatus(project.path, status);
        setIsMenuOpen(false);
    };

    return (
        <div className="group p-5 rounded-xl bg-skin-panel border border-white/5 hover:bg-skin-panel/80 hover:border-white/10 transition-all cursor-pointer relative">
            <div className="flex items-start justify-between mb-4">
                {/* Left Side: Status Badge */}
                <div className="relative">
                    <button
                        ref={buttonRef}
                        onClick={handleMenuToggle}
                        className={`flex items-center gap-2 px-2.5 py-1 rounded-full text-xs font-medium border cursor-pointer hover:opacity-80 transition-opacity ${getStatusColor(project.status)}`}
                    >
                        {getStatusIcon(project.status)}
                        <span>{getStatusLabel(project.status)}</span>
                        <ChevronDown size={12} className="opacity-50" />
                    </button>

                    {/* Status Dropdown Menu */}
                    <AnimatePresence>
                        {isMenuOpen && (
                            <>
                                <div
                                    className="fixed inset-0 z-40"
                                    onClick={(e) => { e.stopPropagation(); setIsMenuOpen(false); }}
                                />
                                <motion.div
                                    initial={{ opacity: 0, scale: 0.95, y: openUpwards ? 10 : -10 }}
                                    animate={{ opacity: 1, scale: 1, y: 0 }}
                                    exit={{ opacity: 0, scale: 0.95 }}
                                    transition={{ duration: 0.15 }}
                                    className={`absolute ${openUpwards ? 'bottom-full mb-2 origin-bottom' : 'top-full mt-2 origin-top'} left-0 z-50 bg-gray-900/95 backdrop-blur-md border border-white/10 rounded-lg shadow-xl overflow-hidden min-w-[150px]`}
                                >
                                    {statusOptions.map(option => (
                                        <button
                                            key={option.value}
                                            onClick={(e) => handleStatusClick(e, option.value)}
                                            className="w-full flex items-center gap-2 px-3 py-2 text-sm text-white/80 hover:bg-white/10 transition-colors cursor-pointer"
                                        >
                                            {option.icon}
                                            <span>{option.label}</span>
                                        </button>
                                    ))}
                                </motion.div>
                            </>
                        )}
                    </AnimatePresence>
                </div>

                {/* Right Side: ID + Delete Button */}
                <div className="flex items-center gap-3">
                    <span className="text-xs text-white/30 font-mono">{project.id}</span>
                    <button
                        onClick={(e) => { e.stopPropagation(); onDelete(project); }}
                        className="p-1.5 rounded-lg text-gray-500 hover:text-red-500 hover:bg-red-500/10 transition-colors cursor-pointer opacity-0 group-hover:opacity-100"
                        title="Eliminar proyecto"
                    >
                        <Trash2 size={16} />
                    </button>
                </div>
            </div>

            <h3 className="text-lg font-semibold text-white/90 mb-1 truncate">{project.name}</h3>
            <p className="text-xs text-white/40 truncate mb-4 font-mono">{project.path}</p>

            <div className="flex items-center justify-between text-xs text-white/30 pt-4 border-t border-white/5">
                <span>{new Date(project.createdAt).toLocaleDateString()}</span>
                <button
                    onClick={(e) => { e.stopPropagation(); onOpen(project.path); }}
                    className="flex items-center gap-1 text-gray-400 hover:text-blue-400 transition-colors duration-200 cursor-pointer"
                >
                    <FolderOpen size={14} />
                    <span>Abrir carpeta</span>
                </button>
            </div>
        </div>
    );
};

export const ProjectListItem = ({ project, onUpdateStatus, onDelete, onOpen, style }: ProjectCardProps) => {
    const [isMenuOpen, setIsMenuOpen] = useState(false);
    const [openUpwards, setOpenUpwards] = useState(false);
    const buttonRef = useRef<HTMLButtonElement>(null);
    const { showPathColumn } = usePreferences();

    const handleMenuToggle = (e: React.MouseEvent) => {
        e.stopPropagation();

        if (!isMenuOpen && buttonRef.current) {
            const rect = buttonRef.current.getBoundingClientRect();
            const spaceBelow = window.innerHeight - rect.bottom;
            // Si hay menos de 220px abajo, abre hacia arriba
            setOpenUpwards(spaceBelow < 220);
        }

        setIsMenuOpen(!isMenuOpen);
    };

    const handleStatusClick = (e: React.MouseEvent, status: Project['status']) => {
        e.stopPropagation();
        onUpdateStatus(project.path, status);
        setIsMenuOpen(false);
    };

    return (
        <div
            className="group border-b border-white/5 hover:bg-white/5 transition-colors grid items-center"
            style={style}
        >
            <div className="px-4 py-4 text-xs text-white/30 font-mono truncate">{project.id}</div>
            <div className="px-4 py-4 text-sm text-white/90 font-medium min-w-0 truncate overflow-hidden whitespace-nowrap" title={!showPathColumn ? project.path : project.name}>{project.name}</div>
            {showPathColumn && (
                <div className="px-4 py-4 text-xs text-white/40 font-mono min-w-0 truncate overflow-hidden whitespace-nowrap" title={project.path}>{project.path}</div>
            )}
            <div className="px-4 py-4">
                <div className="relative inline-block">
                    <button
                        ref={buttonRef}
                        onClick={handleMenuToggle}
                        className={`flex items-center gap-2 px-2.5 py-1 rounded-full text-xs font-medium border cursor-pointer hover:opacity-80 transition-opacity ${getStatusColor(project.status)}`}
                    >
                        {getStatusIcon(project.status)}
                        <span>{getStatusLabel(project.status)}</span>
                        <ChevronDown size={12} className="opacity-50" />
                    </button>

                    {/* Status Dropdown Menu */}
                    <AnimatePresence>
                        {isMenuOpen && (
                            <>
                                <div
                                    className="fixed inset-0 z-40"
                                    onClick={(e) => { e.stopPropagation(); setIsMenuOpen(false); }}
                                />
                                <motion.div
                                    initial={{ opacity: 0, scale: 0.95, y: openUpwards ? 10 : -10 }}
                                    animate={{ opacity: 1, scale: 1, y: 0 }}
                                    exit={{ opacity: 0, scale: 0.95 }}
                                    transition={{ duration: 0.15 }}
                                    className={`absolute ${openUpwards ? 'bottom-full mb-2 origin-bottom' : 'top-full mt-2 origin-top'} left-0 z-50 bg-gray-900/95 backdrop-blur-md border border-white/10 rounded-lg shadow-xl overflow-hidden min-w-[150px]`}
                                >
                                    {statusOptions.map(option => (
                                        <button
                                            key={option.value}
                                            onClick={(e) => handleStatusClick(e, option.value)}
                                            className="w-full flex items-center gap-2 px-3 py-2 text-sm text-white/80 hover:bg-white/10 transition-colors cursor-pointer"
                                        >
                                            {option.icon}
                                            <span>{option.label}</span>
                                        </button>
                                    ))}
                                </motion.div>
                            </>
                        )}
                    </AnimatePresence>
                </div>
            </div>
            <div className="px-4 py-4">
                <div className="flex items-center justify-end gap-2">
                    <button
                        onClick={(e) => { e.stopPropagation(); onOpen(project.path); }}
                        className="flex items-center gap-1 px-3 py-1.5 rounded-lg text-xs text-gray-400 hover:text-blue-400 hover:bg-blue-400/10 transition-colors duration-200 cursor-pointer"
                        title="Abrir carpeta"
                    >
                        <FolderOpen size={14} />
                        <span className="hidden xl:inline">Abrir</span>
                    </button>
                    <button
                        onClick={(e) => { e.stopPropagation(); onDelete(project); }}
                        className="flex items-center gap-1 px-3 py-1.5 rounded-lg text-xs text-gray-500 hover:text-red-500 hover:bg-red-500/10 transition-colors duration-200 cursor-pointer"
                        title="Eliminar proyecto"
                    >
                        <Trash2 size={14} />
                        <span className="hidden xl:inline">Eliminar</span>
                    </button>
                </div>
            </div>
        </div>
    );
};
