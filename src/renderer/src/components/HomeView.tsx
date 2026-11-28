import { useState, useEffect, useRef } from 'react';
import { motion, AnimatePresence } from 'framer-motion';
import { Plus, FolderSearch, LayoutGrid, List, FileText, Folder, X, ArrowLeft, ArrowDown01, ArrowUp01 } from 'lucide-react';
import { Project } from '../types';
import { Toast } from './Toast';
import { ProjectCard, ProjectListItem } from './ProjectCard';
import { usePreferences } from '../contexts/PreferencesContext';

// --- Interfaces ---

interface HomeViewProps {
    projects: Project[];
    onCreateNew: () => void;
    onUpdateProjectStatus: (path: string, newStatus: Project['status']) => void;
    onDeleteProject: (id: string) => void;
    onImportProjects: (projects: Project[]) => number;
    onClearProjects: () => void;
}

// --- Internal Components ---

const DeleteModal = ({ project, onClose, onDeleteFromList, onDeleteWithFiles }: {
    project: Project;
    onClose: () => void;
    onDeleteFromList: () => void;
    onDeleteWithFiles: () => void;
}) => {
    return (
        <div className="fixed inset-0 z-50 flex items-center justify-center bg-black/60 backdrop-blur-sm" onClick={onClose}>
            <div className="bg-gray-900/95 backdrop-blur-md border border-white/10 rounded-xl shadow-2xl p-6 max-w-md w-full mx-4" onClick={(e) => e.stopPropagation()}>
                <div className="flex items-center justify-between mb-4">
                    <h3 className="text-xl font-bold text-white">Eliminar Proyecto: {project.name}</h3>
                    <button
                        onClick={onClose}
                        className="p-1 rounded-lg hover:bg-white/10 text-white/60 hover:text-white transition-colors"
                    >
                        <Plus className="rotate-45" size={20} />
                    </button>
                </div>

                <p className="text-white/70 mb-6">¿Qué acción deseas realizar?</p>

                <div className="space-y-3">
                    <button
                        onClick={onDeleteFromList}
                        className="w-full flex items-center justify-center gap-2 px-4 py-3 rounded-lg bg-gray-700 hover:bg-gray-600 text-white transition-colors duration-200 cursor-pointer"
                    >
                        <span>Solo quitar de la lista</span>
                    </button>

                    <button
                        onClick={onDeleteWithFiles}
                        className="w-full flex items-center justify-center gap-2 px-4 py-3 rounded-lg bg-red-600 hover:bg-red-500 shadow-lg hover:shadow-red-500/20 text-white transition-all duration-200 cursor-pointer"
                    >
                        <span>🔥 Eliminar archivos y lista</span>
                    </button>

                    <button
                        onClick={onClose}
                        className="w-full flex items-center justify-center gap-2 px-4 py-3 rounded-lg bg-white/5 hover:bg-white/10 text-white/70 hover:text-white transition-colors duration-200 cursor-pointer"
                    >
                        <span>Cancelar</span>
                    </button>
                </div>
            </div>
        </div>
    );
};

// --- Main Component ---

export const HomeView = ({ projects, onCreateNew, onUpdateProjectStatus, onDeleteProject, onImportProjects, onClearProjects }: HomeViewProps) => {
    const [deleteModalProject, setDeleteModalProject] = useState<Project | null>(null);
    const [viewMode, setViewMode] = useState<'grid' | 'list'>('grid');
    const [sortOrder, setSortOrder] = useState<'asc' | 'desc'>('desc');
    const [recentPaths, setRecentPaths] = useState<string[]>([]);
    const [toast, setToast] = useState<{ message: string; type: 'success' | 'error' | 'info'; isVisible: boolean }>({
        message: '',
        type: 'success',
        isVisible: false
    });

    const { showPathColumn } = usePreferences();
    const tableRef = useRef<HTMLDivElement>(null);

    // Load recent paths from localStorage on mount
    useEffect(() => {
        const savedPaths = localStorage.getItem('recent_scan_paths');
        if (savedPaths) {
            try {
                setRecentPaths(JSON.parse(savedPaths));
            } catch (e) {
                console.error('Error parsing recent paths:', e);
            }
        }
    }, []);

    const showToast = (message: string, type: 'success' | 'error' | 'info' = 'success') => {
        setToast({ message, type, isVisible: true });
    };

    const addToRecentPaths = (path: string) => {
        setRecentPaths(prev => {
            // Remove if exists, add to top, limit to 5
            const newPaths = [path, ...prev.filter(p => p !== path)].slice(0, 5);
            localStorage.setItem('recent_scan_paths', JSON.stringify(newPaths));
            return newPaths;
        });
    };

    const removeRecentPath = (path: string) => {
        setRecentPaths(prev => {
            const newPaths = prev.filter(p => p !== path);
            localStorage.setItem('recent_scan_paths', JSON.stringify(newPaths));
            return newPaths;
        });
    };

    const handleScanFolder = async (path?: string) => {
        try {
            let folderPath: string | null | undefined = path;

            // If no path provided, open dialog
            if (!folderPath) {
                folderPath = await window.electronAPI.selectFolder();
            }

            if (!folderPath) return;

            const result = await window.electronAPI.scanDirectory(folderPath);

            if (!result.success) {
                showToast('Error al escanear la carpeta: ' + (result.error || 'Error desconocido'), 'error');
                return;
            }

            const importedCount = onImportProjects(result.projects);

            // If projects found or folder is valid, add to recent
            if (result.projects.length > 0) {
                addToRecentPaths(folderPath);
                showToast(`Se encontraron ${importedCount} proyecto(s)`, 'success');
            } else {
                showToast('No se encontraron proyectos con el formato correcto', 'info');
            }

        } catch (error) {
            console.error('Error scanning folder:', error);
            showToast('Error al escanear la carpeta', 'error');
        }
    };

    const handleOpenFolder = async (path: string) => {
        try {
            await window.electronAPI.openFolder(path);
        } catch (error) {
            console.error('Error opening folder:', error);
            showToast('Error al abrir la carpeta', 'error');
        }
    };

    const handleUpdateStatus = async (path: string, newStatus: Project['status']) => {
        try {
            // Intentar actualizar el archivo en disco
            const result = await window.electronAPI.updateProjectStatusFile(path, newStatus);

            if (result && !result.success) {
                throw new Error(result.error || 'Error desconocido');
            }

            // Si tiene éxito, actualizar la UI
            onUpdateProjectStatus(path, newStatus);
        } catch (error) {
            console.error('Error updating status file:', error);
            showToast('Error al actualizar el estado en el disco', 'error');
        }
    };

    const handleDeleteClick = (project: Project) => {
        setDeleteModalProject(project);
    };

    const handleDeleteFromList = () => {
        if (deleteModalProject) {
            onDeleteProject(deleteModalProject.id);
            setDeleteModalProject(null);
            showToast('Proyecto eliminado de la lista', 'info');
        }
    };

    const handleDeleteWithFiles = async () => {
        if (!deleteModalProject) return;

        try {
            const result = await window.electronAPI.deleteFolder(deleteModalProject.path);

            if (!result.success) {
                console.error('Error deleting folder:', result.error);
                showToast('Error al eliminar los archivos: ' + (result.error || 'Error desconocido'), 'error');
                return;
            }

            // Si tiene éxito, eliminar de la lista
            onDeleteProject(deleteModalProject.id);
            setDeleteModalProject(null);
            showToast('Proyecto y archivos eliminados correctamente', 'success');
        } catch (error) {
            console.error('Error in handleDeleteWithFiles:', error);
            showToast('Error al eliminar los archivos', 'error');
        }
    };

    // Empty State Component
    const EmptyState = () => (
        <div className="flex-1 flex flex-col items-center justify-center text-white/30 space-y-8 p-8">
            <div className="flex flex-col items-center space-y-6">
                <div className="w-24 h-24 rounded-2xl bg-skin-panel flex items-center justify-center mb-2">
                    <FileText size={48} className="opacity-50" />
                </div>
                <div className="text-center">
                    <h2 className="text-2xl font-bold text-white/80 mb-2">No hay proyectos recientes</h2>
                    <p className="max-w-md text-white/40">
                        Comienza generando un nuevo proyecto o escanea una carpeta existente para importar proyectos.
                    </p>
                </div>
                <div className="flex gap-3">
                    <motion.button
                        whileHover={{ scale: 1.05 }}
                        whileTap={{ scale: 0.95 }}
                        transition={{ type: "spring", stiffness: 400, damping: 17 }}
                        onClick={() => handleScanFolder()}
                        className="flex items-center gap-2 px-6 py-3 rounded-xl bg-skin-panel border border-white/10 text-white/80 hover:bg-white/20 transition-colors cursor-pointer"
                    >
                        <FolderSearch size={20} />
                        <span className="font-medium">Escanear Carpeta</span>
                    </motion.button>
                    <motion.button
                        whileHover={{ scale: 1.05 }}
                        whileTap={{ scale: 0.95 }}
                        transition={{ type: "spring", stiffness: 400, damping: 17 }}
                        onClick={onCreateNew}
                        className="flex items-center gap-2 px-6 py-3 rounded-xl bg-blue-600 text-white shadow-lg shadow-blue-600/20 hover:bg-blue-500 transition-colors cursor-pointer"
                    >
                        <Plus size={20} />
                        <span className="font-medium">Generar Proyecto</span>
                    </motion.button>
                </div>
            </div>

            {/* Recent Folders Section */}
            {recentPaths.length > 0 && (
                <div className="w-full max-w-2xl mt-12 animate-in fade-in slide-in-from-bottom-4 duration-500">
                    <h3 className="text-sm font-medium text-white/40 mb-4 uppercase tracking-wider text-center">Carpetas Recientes</h3>
                    <div className="flex flex-col gap-2">
                        {recentPaths.map((path, index) => {
                            const folderName = path.split(/[\\/]/).pop() || path;
                            return (
                                <div
                                    key={index}
                                    onClick={() => handleScanFolder(path)}
                                    className="group flex items-center gap-4 p-3 rounded-xl bg-white/5 border border-white/5 hover:bg-white/10 hover:border-white/20 transition-all cursor-pointer"
                                >
                                    {/* Icon */}
                                    <div className="p-2 rounded-lg bg-blue-500/10 text-blue-400 group-hover:bg-blue-500/20 transition-colors">
                                        <Folder size={20} />
                                    </div>

                                    {/* Text Info */}
                                    <div className="flex-1 min-w-0 flex flex-col">
                                        <span className="text-sm font-medium text-white/90 truncate">
                                            {folderName}
                                        </span>
                                        <span className="text-xs text-white/40 truncate font-mono" title={path}>
                                            {path}
                                        </span>
                                    </div>

                                    {/* Delete Action */}
                                    <button
                                        onClick={(e) => {
                                            e.stopPropagation();
                                            removeRecentPath(path);
                                        }}
                                        className="p-2 rounded-lg text-white/20 hover:text-red-400 hover:bg-red-500/10 transition-all opacity-0 group-hover:opacity-100"
                                        title="Eliminar del historial"
                                    >
                                        <X size={16} />
                                    </button>
                                </div>
                            );
                        })}
                    </div>
                </div>
            )}
        </div>
    );

    // Dynamic Grid Style
    const gridStyle = {
        gridTemplateColumns: showPathColumn
            ? `80px 1fr 1fr max-content max-content` // ID | Name | Path | Status | Actions
            : `80px 1fr max-content max-content`     // ID | Name | Status | Actions
    };

    // Sort projects by ID
    const sortedProjects = [...projects].sort((a, b) => {
        return sortOrder === 'asc'
            ? a.id.localeCompare(b.id)
            : b.id.localeCompare(a.id);
    });

    return (
        <div className="flex-1 flex flex-col overflow-hidden relative">
            <div className="p-8 pb-0">
                {/* Toolbar - Only Visible if there are projects */}
                {projects.length > 0 && (
                    <div className="flex items-center justify-between mb-8">
                        {/* Back Button */}
                        <button
                            onClick={onClearProjects}
                            className="flex items-center gap-2 text-gray-400 hover:text-white transition-colors cursor-pointer"
                        >
                            <ArrowLeft size={20} />
                            <span className="text-lg font-medium">Volver a Carpetas</span>
                        </button>

                        <div className="flex items-center gap-4">
                            {/* Scan Folder Button */}
                            <motion.button
                                whileHover={{ scale: 1.05 }}
                                whileTap={{ scale: 0.95 }}
                                transition={{ type: "spring", stiffness: 400, damping: 17 }}
                                onClick={() => handleScanFolder()}
                                className="flex items-center gap-2 px-4 py-2 rounded-lg bg-skin-panel hover:bg-white/20 text-white/80 transition-colors duration-200 border border-white/5 cursor-pointer"
                                title="Escanear carpeta"
                            >
                                <FolderSearch size={16} />
                                <span className="text-sm font-medium">Escanear</span>
                            </motion.button>

                            {/* Vertical Separator */}
                            <div className="h-8 w-px bg-white/10"></div>

                            {/* Sort Order Toggle */}
                            <motion.button
                                whileHover={{ scale: 1.05 }}
                                whileTap={{ scale: 0.95 }}
                                transition={{ type: "spring", stiffness: 400, damping: 17 }}
                                onClick={() => setSortOrder(prev => prev === 'asc' ? 'desc' : 'asc')}
                                className="flex items-center gap-2 px-4 py-2 rounded-lg bg-skin-panel hover:bg-white/20 text-white/80 transition-colors duration-200 border border-white/5 cursor-pointer"
                                title={`Ordenar por ID (${sortOrder === 'asc' ? 'Ascendente' : 'Descendente'})`}
                            >
                                {sortOrder === 'desc' ? <ArrowDown01 size={16} /> : <ArrowUp01 size={16} />}
                                <span className="text-sm font-medium">Ordenar</span>
                            </motion.button>

                            {/* Vertical Separator */}
                            <div className="h-8 w-px bg-white/10"></div>

                            {/* View Mode Toggle */}
                            <div className="flex items-center gap-1 bg-skin-panel rounded-lg p-1 border border-white/5">
                                <button
                                    onClick={() => setViewMode('grid')}
                                    className={`p-2 rounded-md transition-all duration-200 ${viewMode === 'grid'
                                        ? 'bg-white/20 text-white'
                                        : 'text-white/50 hover:text-white/80'
                                        }`}
                                    title="Vista de cuadrícula"
                                >
                                    <LayoutGrid size={16} />
                                </button>
                                <button
                                    onClick={() => setViewMode('list')}
                                    className={`p-2 rounded-md transition-all duration-200 ${viewMode === 'list'
                                        ? 'bg-white/20 text-white'
                                        : 'text-white/50 hover:text-white/80'
                                        }`}
                                    title="Vista de lista"
                                >
                                    <List size={16} />
                                </button>
                            </div>

                            {/* Vertical Separator */}
                            <div className="h-8 w-px bg-white/10"></div>

                            {/* New Project Button */}
                            <motion.button
                                whileHover={{ scale: 1.05 }}
                                whileTap={{ scale: 0.95 }}
                                transition={{ type: "spring", stiffness: 400, damping: 17 }}
                                onClick={onCreateNew}
                                className="flex items-center gap-2 px-4 py-2 rounded-lg bg-skin-panel hover:bg-white/20 text-white/80 transition-colors duration-200 border border-white/5 cursor-pointer"
                            >
                                <Plus size={16} />
                                <span className="text-sm font-medium">Nuevo</span>
                            </motion.button>
                        </div>
                    </div>
                )}
            </div>

            {/* Content Area - Conditional */}
            {projects.length === 0 ? (
                <EmptyState />
            ) : (
                <div className="flex-1 overflow-y-auto px-8 pb-8">
                    {/* Grid View */}
                    {viewMode === 'grid' && (
                        <motion.div
                            className="grid grid-cols-1 md:grid-cols-2 lg:grid-cols-3 gap-4"
                            variants={{
                                hidden: { opacity: 0 },
                                show: {
                                    opacity: 1,
                                    transition: {
                                        staggerChildren: 0.1
                                    }
                                }
                            }}
                            initial="hidden"
                            animate="show"
                        >
                            <AnimatePresence mode='popLayout'>
                                {sortedProjects.map(project => (
                                    <motion.div
                                        key={project.id}
                                        layout
                                        variants={{
                                            hidden: { opacity: 0, y: 20 },
                                            show: { opacity: 1, y: 0 }
                                        }}
                                        exit={{ opacity: 0, scale: 0.9 }}
                                        transition={{ duration: 0.2 }}
                                    >
                                        <ProjectCard
                                            project={project}
                                            onUpdateStatus={handleUpdateStatus}
                                            onDelete={handleDeleteClick}
                                            onOpen={handleOpenFolder}
                                        />
                                    </motion.div>
                                ))}
                            </AnimatePresence>
                        </motion.div>
                    )}

                    {/* List View (Resizable Grid) */}
                    {viewMode === 'list' && (
                        <div ref={tableRef} className="bg-skin-panel rounded-xl border border-white/10 backdrop-blur-md overflow-hidden flex flex-col w-full">
                            {/* Header */}
                            <div className="grid items-center border-b border-white/10 bg-white/5 gap-4" style={gridStyle}>
                                <div className="relative px-4 py-3 text-xs font-medium text-white/60 uppercase tracking-wider truncate">
                                    ID
                                </div>
                                <div className="relative px-4 py-3 text-xs font-medium text-white/60 uppercase tracking-wider truncate">
                                    Nombre
                                </div>
                                {showPathColumn && (
                                    <div className="relative px-4 py-3 text-xs font-medium text-white/60 uppercase tracking-wider truncate">
                                        Ruta
                                    </div>
                                )}
                                <div className="relative px-4 py-3 text-xs font-medium text-white/60 uppercase tracking-wider truncate">
                                    Estado
                                </div>
                                <div className="relative px-4 py-3 text-xs font-medium text-white/60 uppercase tracking-wider text-right truncate">
                                    Acciones
                                </div>
                            </div>

                            {/* Body */}
                            <motion.div
                                className="flex-1 overflow-y-auto"
                                variants={{
                                    hidden: { opacity: 0 },
                                    show: {
                                        opacity: 1,
                                        transition: {
                                            staggerChildren: 0.05
                                        }
                                    }
                                }}
                                initial="hidden"
                                animate="show"
                            >
                                <AnimatePresence mode='popLayout'>
                                    {sortedProjects.map(project => (
                                        <motion.div
                                            key={project.id}
                                            layout
                                            variants={{
                                                hidden: { opacity: 0, x: -20 },
                                                show: { opacity: 1, x: 0 }
                                            }}
                                            exit={{ opacity: 0, x: -20 }}
                                            transition={{ duration: 0.2 }}
                                        >
                                            <ProjectListItem
                                                project={project}
                                                onUpdateStatus={handleUpdateStatus}
                                                onDelete={handleDeleteClick}
                                                onOpen={handleOpenFolder}
                                                style={gridStyle}
                                            />
                                        </motion.div>
                                    ))}
                                </AnimatePresence>
                            </motion.div>
                        </div>
                    )}
                </div>
            )}

            {/* Delete Confirmation Modal */}
            {deleteModalProject && (
                <DeleteModal
                    project={deleteModalProject}
                    onClose={() => setDeleteModalProject(null)}
                    onDeleteFromList={handleDeleteFromList}
                    onDeleteWithFiles={handleDeleteWithFiles}
                />
            )}

            {/* Toast Notifications */}
            <Toast
                message={toast.message}
                type={toast.type}
                isVisible={toast.isVisible}
                onClose={() => setToast(prev => ({ ...prev, isVisible: false }))}
            />
        </div>
    );
};
