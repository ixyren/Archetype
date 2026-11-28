import { ReactNode } from 'react';

interface LayoutProps {
    children: ReactNode;
}

export const Layout = ({ children }: LayoutProps) => {
    return (
        <div className="h-screen w-screen overflow-hidden text-white flex flex-col" style={{ background: 'var(--bg-app)' }}>
            {/* Content Container */}
            <div className="flex-1 flex flex-col relative z-10 overflow-hidden overflow-x-hidden">
                {children}
            </div>
        </div>
    );
};
