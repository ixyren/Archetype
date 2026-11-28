import React, { createContext, useState, ReactNode } from 'react';

type NotificationType = 'success' | 'error' | 'info';

interface NotificationContextType {
    showToast: (message: string, type?: NotificationType) => void;
    showConfirm: (title: string, message: string, onConfirm: () => void) => void;
}

export const NotificationContext = createContext<NotificationContextType | undefined>(undefined);

interface NotificationProviderProps {
    children: ReactNode;
}

export const NotificationProvider: React.FC<NotificationProviderProps> = ({ children }) => {
    const [toast, setToast] = useState<{ message: string; type: NotificationType; visible: boolean }>({
        message: '',
        type: 'info',
        visible: false
    });

    const [confirm, setConfirm] = useState<{
        title: string;
        message: string;
        visible: boolean;
        onConfirm: () => void;
    }>({
        title: '',
        message: '',
        visible: false,
        onConfirm: () => { }
    });

    const showToast = (message: string, type: NotificationType = 'info') => {
        setToast({ message, type, visible: true });
    };

    const hideToast = () => {
        setToast(prev => ({ ...prev, visible: false }));
    };

    const showConfirm = (title: string, message: string, onConfirm: () => void) => {
        setConfirm({ title, message, visible: true, onConfirm });
    };

    const hideConfirm = () => {
        setConfirm(prev => ({ ...prev, visible: false }));
    };

    const handleConfirm = () => {
        confirm.onConfirm();
        hideConfirm();
    };

    return (
        <NotificationContext.Provider value={{ showToast, showConfirm }}>
            {children}

            {/* Toast Notification */}
            {toast.visible && (
                <Toast message={toast.message} type={toast.type} onClose={hideToast} />
            )}

            {/* Confirm Modal */}
            {confirm.visible && (
                <ConfirmModal
                    title={confirm.title}
                    message={confirm.message}
                    onConfirm={handleConfirm}
                    onCancel={hideConfirm}
                />
            )}
        </NotificationContext.Provider>
    );
};

// Toast Component
interface ToastProps {
    message: string;
    type: NotificationType;
    onClose: () => void;
}

const Toast: React.FC<ToastProps> = ({ message, type, onClose }) => {
    React.useEffect(() => {
        const timer = setTimeout(() => {
            onClose();
        }, 3000);
        return () => clearTimeout(timer);
    }, [onClose]);

    const getIcon = () => {
        switch (type) {
            case 'success': return '✓';
            case 'error': return '✕';
            case 'info': return 'ℹ';
        }
    };

    const getColorClass = () => {
        switch (type) {
            case 'success': return 'toast-success';
            case 'error': return 'toast-error';
            case 'info': return 'toast-info';
        }
    };

    return (
        <div className={`fixed bottom-6 right-6 z-50 flex items-center gap-3 px-4 py-3 rounded-lg border backdrop-blur-md shadow-xl animate-in slide-in-from-bottom-5 fade-in duration-300 ${getColorClass()}`}>
            <span className="text-lg font-bold">{getIcon()}</span>
            <span className="text-sm font-medium">{message}</span>
        </div>
    );
};

// Confirm Modal Component
interface ConfirmModalProps {
    title: string;
    message: string;
    onConfirm: () => void;
    onCancel: () => void;
}

const ConfirmModal: React.FC<ConfirmModalProps> = ({ title, message, onConfirm, onCancel }) => {
    return (
        <div className="fixed inset-0 z-50 flex items-center justify-center bg-black/50 backdrop-blur-sm animate-in fade-in duration-200">
            <div className="bg-slate-900/95 backdrop-blur-xl border border-white/10 rounded-xl shadow-2xl p-6 max-w-md w-full mx-4 animate-in zoom-in-95 duration-200">
                <h3 className="text-xl font-bold text-white mb-3">{title}</h3>
                <p className="text-white/70 mb-6 whitespace-pre-line">{message}</p>

                <div className="flex gap-3 justify-end">
                    <button
                        onClick={onCancel}
                        className="px-4 py-2 rounded-lg bg-white/5 border border-white/10 hover:bg-white/10 text-white transition-colors"
                    >
                        Cancelar
                    </button>
                    <button
                        onClick={onConfirm}
                        className="px-4 py-2 rounded-lg bg-primary text-white hover:opacity-90 transition-opacity"
                    >
                        Confirmar
                    </button>
                </div>
            </div>
        </div>
    );
};
