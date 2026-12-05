export type WorldState = "ready" | "empty" | "unavailable";

export interface ServerEntry {
  id: string;
  name: string;
  address: string;
  password: string;
  favorite: boolean;
  lastPlayed: number | null;
}

export interface Settings {
  nickname: string;
  gameDir: string;
  servers: ServerEntry[];
  selectedServer: string | null;
  closeOnLaunch: boolean;
  reducedEffects: boolean;
}

export interface OnlineStatus {
  online: true;
  ping: number;
  version: string;
  compatible: boolean;
  players: number;
  maxPlayers: number;
  hostName: string;
  worldName: string;
  world: WorldState;
  revision: number;
  savedAt: number;
  savedBy: string;
  autosave: boolean;
  password: boolean;
}

export interface OfflineStatus {
  online: false;
  error: string;
}

export type ServerStatus = OnlineStatus | OfflineStatus;

export type ExeState = "ok" | "missing" | "steam" | "unknown";

export interface GameStatus {
  dir: string;
  exe: ExeState;
  modInstalled: boolean;
  missingFiles: string[];
}

export interface BetaKey {
  machineId: string;
  command: string;
  key: string;
  valid: boolean;
}

export interface ArtImage {
  name: string;
  url: string;
}

export interface AppInfo {
  version: string;
}

export interface Backend {
  appInfo(): Promise<AppInfo>;
  loadSettings(): Promise<Settings>;
  saveSettings(settings: Settings): Promise<Settings>;
  queryServer(address: string): Promise<ServerStatus>;
  detectGame(): Promise<GameStatus>;
  setGameDir(dir: string): Promise<GameStatus>;
  gameArt(): Promise<ArtImage[]>;
  pickGameDir(): Promise<string | null>;
  betaKey(): Promise<BetaKey>;
  setBetaKey(key: string): Promise<BetaKey>;
  launch(serverId: string): Promise<void>;
  openUrl(url: string): Promise<void>;
  copyText(text: string): Promise<void>;
  minimize(): Promise<void>;
  quit(): Promise<void>;
}
