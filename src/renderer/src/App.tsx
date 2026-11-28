import { useState, useEffect } from 'react';
import { motion, AnimatePresence } from 'framer-motion';
import { Layout } from './components/Layout';
import { PresetEditor } from './components/PresetEditor';
import { TitleBar } from './components/TitleBar';
import { Sidebar } from './components/Sidebar';
import { HomeView } from './components/HomeView';
import { GenerateView } from './components/GenerateView';
import { SettingsView } from './components/SettingsView';
import { Project, Preset } from './types';
import { ThemeProvider } from './contexts/ThemeContext';
import { NotificationProvider } from './contexts/NotificationContext';
import { PresetProvider } from './contexts/PresetContext';
import { PreferencesProvider } from './contexts/PreferencesContext';

function App(): JSX.Element {
  const [activeView, setActiveView] = useState<'home' | 'generate' | 'editor' | 'settings'>('home');
  const [projects, setProjects] = useState<Project[]>([]);
  const [presets, setPresets] = useState<Preset[]>([]);

  // Load data from localStorage on mount
  useEffect(() => {
    const savedProjects = localStorage.getItem('folder-manager-projects');
    if (savedProjects) {
      setProjects(JSON.parse(savedProjects));
    }

    const savedPresets = localStorage.getItem('folder-manager-presets');
    if (savedPresets) {
      setPresets(JSON.parse(savedPresets));
    }
  }, []);

  // Save projects to localStorage whenever they change
  useEffect(() => {
    localStorage.setItem('folder-manager-projects', JSON.stringify(projects));
  }, [projects]);

  // Reload presets when entering Generate view (in case they changed)
  useEffect(() => {
    if (activeView === 'generate') {
      const savedPresets = localStorage.getItem('folder-manager-presets');
      if (savedPresets) {
        setPresets(JSON.parse(savedPresets));
      }
    }
  }, [activeView]);


  const handleCreateProject = (newProject: Project) => {
    setProjects([newProject, ...projects]);
    setActiveView('home');
  };

  const handleUpdateProjectStatus = (path: string, newStatus: Project['status']) => {
    setProjects(prev => prev.map(p =>
      p.path === path ? { ...p, status: newStatus } : p
    ));
  };

  const handleDeleteProject = (id: string) => {
    setProjects(projects.filter(p => p.id !== id));
  };

  const handleImportProjects = (newProjects: Project[]) => {
    // Filter out duplicates by ID and Path
    const uniqueProjects = newProjects.filter(newProject => {
      const existsById = projects.some(p => p.id === newProject.id);
      const existsByPath = projects.some(p => p.path === newProject.path);
      return !existsById && !existsByPath;
    });

    // Add unique projects to the beginning of the list
    if (uniqueProjects.length > 0) {
      setProjects([...uniqueProjects, ...projects]);
    }

    return uniqueProjects.length;
  };

  const handleClearProjects = () => {
    setProjects([]);
  };

  return (
    <PresetProvider>
      <PreferencesProvider>
        <NotificationProvider>
          <ThemeProvider>
            <Layout>
              <TitleBar />

              {/* Main Area: Sidebar + Content */}
              <div className="flex-1 flex overflow-hidden">

                <Sidebar activeView={activeView} setActiveView={setActiveView} />

                {/* Main Content View */}
                <main className="flex-1 overflow-hidden bg-transparent relative flex flex-col min-w-0">
                  <AnimatePresence mode="wait">
                    {activeView === 'home' && (
                      <motion.div
                        key="home"
                        initial={{ opacity: 0, y: 20 }}
                        animate={{ opacity: 1, y: 0 }}
                        exit={{ opacity: 0, y: -20 }}
                        transition={{ duration: 0.3 }}
                        className="flex-1 flex flex-col overflow-hidden"
                      >
                        <HomeView
                          projects={projects}
                          onCreateNew={() => setActiveView('generate')}
                          onUpdateProjectStatus={handleUpdateProjectStatus}
                          onDeleteProject={handleDeleteProject}
                          onImportProjects={handleImportProjects}
                          onClearProjects={handleClearProjects}
                        />
                      </motion.div>
                    )}

                    {activeView === 'generate' && (
                      <motion.div
                        key="generate"
                        initial={{ opacity: 0, y: 20 }}
                        animate={{ opacity: 1, y: 0 }}
                        exit={{ opacity: 0, y: -20 }}
                        transition={{ duration: 0.3 }}
                        className="flex-1 flex flex-col overflow-hidden"
                      >
                        <GenerateView
                          presets={presets}
                          projects={projects}
                          onGenerate={handleCreateProject}
                          onCancel={() => setActiveView('home')}
                          onNavigateToEditor={() => setActiveView('editor')}
                        />
                      </motion.div>
                    )}

                    {activeView === 'editor' && (
                      <motion.div
                        key="editor"
                        initial={{ opacity: 0, y: 20 }}
                        animate={{ opacity: 1, y: 0 }}
                        exit={{ opacity: 0, y: -20 }}
                        transition={{ duration: 0.3 }}
                        className="flex-1 overflow-hidden p-6 flex flex-col min-w-0"
                      >
                        <PresetEditor />
                      </motion.div>
                    )}

                    {activeView === 'settings' && (
                      <motion.div
                        key="settings"
                        initial={{ opacity: 0, y: 20 }}
                        animate={{ opacity: 1, y: 0 }}
                        exit={{ opacity: 0, y: -20 }}
                        transition={{ duration: 0.3 }}
                        className="flex-1 flex flex-col overflow-hidden"
                      >
                        <SettingsView />
                      </motion.div>
                    )}
                  </AnimatePresence>
                </main>
              </div>
            </Layout>
          </ThemeProvider>
        </NotificationProvider>
      </PreferencesProvider>
    </PresetProvider>
  )
}

export default App
