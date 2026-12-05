import { createBackend } from "./backend";
import { isValidNickname } from "./format";
import { DEFAULT_PALETTE, extractPalette, type Palette } from "./palette";
import type { AppInfo, ArtImage, Backend, BetaKey, GameStatus, ServerEntry, ServerStatus, Settings } from "./types";

export type DialogState = { mode: "add" } | { mode: "edit"; id: string } | null;

const REFRESH_MS = 15000;
const LAUNCH_GRACE_MS = 1400;

function messageOf(error: unknown): string {
  if (typeof error === "string") {
    return error;
  }
  if (error instanceof Error) {
    return error.message;
  }
  return "Something went wrong.";
}

function sortServers(servers: ServerEntry[]): ServerEntry[] {
  return [...servers].sort((a, b) => {
    if (a.favorite !== b.favorite) {
      return a.favorite ? -1 : 1;
    }
    const played = (b.lastPlayed ?? 0) - (a.lastPlayed ?? 0);
    return played !== 0 ? played : a.name.localeCompare(b.name);
  });
}

class Launcher {
  private backend: Backend | null = null;
  private saveTimer: ReturnType<typeof setTimeout> | null = null;
  private refreshTimer: ReturnType<typeof setInterval> | null = null;
  private palettes = new Map<string, Palette>();

  booted = $state(false);
  fatal = $state<string | null>(null);
  info = $state<AppInfo>({ version: "" });
  settings = $state<Settings>({
    nickname: "",
    gameDir: "",
    servers: [],
    selectedServer: null,
    closeOnLaunch: true,
    reducedEffects: false,
  });
  statuses = $state<Record<string, ServerStatus>>({});
  probing = $state<Record<string, boolean>>({});
  game = $state<GameStatus | null>(null);
  key = $state<BetaKey | null>(null);
  launching = $state(false);
  launched = $state(false);
  notice = $state<{ tone: "bad" | "good"; text: string } | null>(null);
  settingsOpen = $state(false);
  dialog = $state<DialogState>(null);
  art = $state<ArtImage[]>([]);
  artIndex = $state(0);
  palette = $state<Palette>(DEFAULT_PALETTE);

  servers = $derived(sortServers(this.settings.servers));
  selected = $derived(this.settings.servers.find((s) => s.id === this.settings.selectedServer) ?? null);
  selectedStatus = $derived(this.selected ? this.statuses[this.selected.id] : undefined);
  gameReady = $derived(
    this.game !== null && (this.game.exe === "ok" || this.game.exe === "unknown") && this.game.modInstalled,
  );
  gameVerified = $derived(this.gameReady && this.game?.exe === "ok");
  keyReady = $derived(this.key?.valid === true);
  nicknameReady = $derived(isValidNickname(this.settings.nickname));
  setupDone = $derived(this.gameReady && this.keyReady);

  blocker = $derived.by((): string | null => {
    if (!this.gameReady) {
      return "Point the launcher at your GTA San Andreas 1.0 US folder";
    }
    if (!this.keyReady) {
      return "Add your beta key in settings";
    }
    if (!this.nicknameReady) {
      return "Pick a nickname: letters, digits, _ [ ]";
    }
    if (!this.selected) {
      return "Add a server to play";
    }
    const status = this.selectedStatus;
    if (!status) {
      return "Checking the server";
    }
    if (!status.online) {
      return this.probing[this.selected.id] ? "Checking the server" : null;
    }
    if (!status.compatible) {
      return `The server runs ${status.version}; you have ${this.info.version}`;
    }
    if (status.password && !this.selected.password) {
      return "This server needs a password. Edit the server to add it.";
    }
    return null;
  });

  caution = $derived.by((): string | null => {
    const status = this.selectedStatus;
    if (this.blocker || !status || status.online) {
      return null;
    }
    return "No answer yet. The game will still try to join.";
  });

  async init(): Promise<void> {
    try {
      this.backend = await createBackend();
      const [info, settings, game, key] = await Promise.all([
        this.backend.appInfo(),
        this.backend.loadSettings(),
        this.backend.detectGame(),
        this.backend.betaKey(),
      ]);
      this.info = info;
      this.settings = settings;
      this.game = game;
      this.key = key;
      if (!this.selected && settings.servers.length > 0) {
        this.settings.selectedServer = sortServers(settings.servers)[0].id;
      }
      this.booted = true;
      void this.refreshAll();
      void this.loadArt();
      this.refreshTimer = setInterval(() => {
        if (!document.hidden && !this.launching) {
          void this.refreshAll();
        }
      }, REFRESH_MS);
    } catch (error) {
      this.fatal = messageOf(error);
    }
  }

  dispose(): void {
    if (this.refreshTimer) {
      clearInterval(this.refreshTimer);
    }
  }

  async loadArt(): Promise<void> {
    if (!this.backend) {
      return;
    }
    let images: ArtImage[] = [];
    try {
      images = await this.backend.gameArt();
    } catch {
      images = [];
    }
    for (const image of this.art) {
      if (image.url.startsWith("blob:")) {
        URL.revokeObjectURL(image.url);
      }
    }
    this.palettes.clear();
    this.art = images;
    this.artIndex = 0;
    await this.showArt(0);
  }

  async showArt(index: number): Promise<void> {
    const count = this.art.length;
    if (count === 0) {
      this.palette = DEFAULT_PALETTE;
      return;
    }
    const next = ((index % count) + count) % count;
    const image = this.art[next];
    let palette = this.palettes.get(image.url);
    if (!palette) {
      palette = await extractPalette(image.url).catch(() => DEFAULT_PALETTE);
      this.palettes.set(image.url, palette);
    }
    if (this.art[next] === image) {
      this.artIndex = next;
      this.palette = palette;
    }
  }

  async refresh(id: string): Promise<void> {
    const server = this.settings.servers.find((s) => s.id === id);
    if (!server || !this.backend || this.probing[id]) {
      return;
    }
    this.probing[id] = true;
    try {
      this.statuses[id] = await this.backend.queryServer(server.address);
    } catch (error) {
      this.statuses[id] = { online: false, error: messageOf(error) };
    } finally {
      this.probing[id] = false;
    }
  }

  refreshAll(): Promise<void[]> {
    return Promise.all(this.settings.servers.map((server) => this.refresh(server.id)));
  }

  select(id: string): void {
    if (this.settings.selectedServer === id) {
      return;
    }
    this.settings.selectedServer = id;
    this.notice = null;
    void this.persist();
    void this.refresh(id);
  }

  async upsertServer(entry: { id?: string; name: string; address: string; password: string }): Promise<void> {
    const name = entry.name.trim();
    const address = entry.address.trim().includes(":") ? entry.address.trim() : `${entry.address.trim()}:6767`;
    const existing = entry.id ? this.settings.servers.find((s) => s.id === entry.id) : undefined;
    if (existing) {
      const moved = existing.address !== address;
      existing.name = name;
      existing.address = address;
      existing.password = entry.password;
      if (moved) {
        delete this.statuses[existing.id];
      }
    } else {
      const id = crypto.randomUUID();
      this.settings.servers.push({ id, name, address, password: entry.password, favorite: false, lastPlayed: null });
      this.settings.selectedServer = id;
    }
    this.dialog = null;
    await this.persist();
    void this.refresh(existing?.id ?? this.settings.selectedServer ?? "");
  }

  async removeServer(id: string): Promise<void> {
    this.settings.servers = this.settings.servers.filter((s) => s.id !== id);
    delete this.statuses[id];
    if (this.settings.selectedServer === id) {
      this.settings.selectedServer = sortServers(this.settings.servers)[0]?.id ?? null;
    }
    this.dialog = null;
    await this.persist();
  }

  toggleFavorite(id: string): void {
    const server = this.settings.servers.find((s) => s.id === id);
    if (server) {
      server.favorite = !server.favorite;
      void this.persist();
    }
  }

  setNickname(value: string): void {
    this.settings.nickname = value.slice(0, 24);
    this.persistSoon();
  }

  setPreference(key: "closeOnLaunch" | "reducedEffects", value: boolean): void {
    this.settings[key] = value;
    void this.persist();
  }

  async pickGameDir(): Promise<void> {
    if (!this.backend) {
      return;
    }
    const dir = await this.backend.pickGameDir();
    if (dir) {
      this.game = await this.backend.setGameDir(dir);
      this.settings.gameDir = this.game.dir;
      void this.loadArt();
    }
  }

  async redetectGame(): Promise<void> {
    if (this.backend) {
      this.game = await this.backend.detectGame();
      void this.loadArt();
    }
  }

  async setBetaKey(value: string): Promise<void> {
    if (this.backend) {
      this.key = await this.backend.setBetaKey(value.trim());
    }
  }

  copy(text: string): Promise<void> {
    return this.backend?.copyText(text) ?? Promise.resolve();
  }

  open(url: string): Promise<void> {
    return this.backend?.openUrl(url) ?? Promise.resolve();
  }

  minimize(): Promise<void> {
    return this.backend?.minimize() ?? Promise.resolve();
  }

  quit(): Promise<void> {
    return this.backend?.quit() ?? Promise.resolve();
  }

  async play(): Promise<void> {
    const server = this.selected;
    if (!this.backend || !server || this.blocker || this.launching) {
      return;
    }
    this.launching = true;
    this.notice = null;
    try {
      await this.flush();
      await this.backend.launch(server.id);
      server.lastPlayed = Math.floor(Date.now() / 1000);
      this.launched = true;
      if (this.settings.closeOnLaunch) {
        this.notice = { tone: "good", text: "Closing the launcher to free memory for the game." };
        setTimeout(() => void this.quit(), LAUNCH_GRACE_MS);
        return;
      }
      this.notice = { tone: "good", text: "San Andreas is starting. The launcher stays open." };
    } catch (error) {
      this.notice = { tone: "bad", text: messageOf(error) };
    }
    this.launching = false;
  }

  private persistSoon(): void {
    if (this.saveTimer) {
      clearTimeout(this.saveTimer);
    }
    this.saveTimer = setTimeout(() => void this.persist(), 400);
  }

  private async flush(): Promise<void> {
    if (this.saveTimer) {
      clearTimeout(this.saveTimer);
      this.saveTimer = null;
    }
    await this.persist();
  }

  private async persist(): Promise<void> {
    if (!this.backend) {
      return;
    }
    try {
      const saved = await this.backend.saveSettings($state.snapshot(this.settings));
      this.settings.gameDir = saved.gameDir;
    } catch (error) {
      this.notice = { tone: "bad", text: `Settings were not saved: ${messageOf(error)}` };
    }
  }
}

export const launcher = new Launcher();
