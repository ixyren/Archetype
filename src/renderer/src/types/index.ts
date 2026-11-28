export interface FolderStructure {
  id: string;
  name: string;
  type: 'folder' | 'file';
  children?: FolderStructure[];
}

export interface Preset {
  id: string;
  name: string;
  structure: FolderStructure[];
}

export type ProjectStatus = 'pending' | 'completed' | 'failed' | 'document';

export interface Project {
  id: string;
  name: string;
  path: string;
  status: ProjectStatus;
  createdAt: string;
  presetId: string;
}
