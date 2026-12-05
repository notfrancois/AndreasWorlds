import type { ArtImage, Backend, BetaKey, GameStatus, ServerStatus, Settings } from "./types";

const now = () => Math.floor(Date.now() / 1000);

const statuses: Record<string, ServerStatus> = {
  "192.168.1.20:6767": {
    online: true,
    ping: 18,
    version: "0.3.0-alpha",
    compatible: true,
    players: 3,
    maxPlayers: 8,
    hostName: "Smoke",
    worldName: "grove-street",
    world: "ready",
    revision: 42,
    savedAt: now() - 2 * 3600,
    savedBy: "Smoke",
    autosave: true,
    password: false,
  },
  "coop.example.net:6767": {
    online: true,
    ping: 96,
    version: "0.3.0-alpha",
    compatible: true,
    players: 0,
    maxPlayers: 8,
    hostName: "",
    worldName: "default",
    world: "empty",
    revision: 0,
    savedAt: 0,
    savedBy: "",
    autosave: true,
    password: true,
  },
  "10.0.0.5:7777": {
    online: true,
    ping: 182,
    version: "0.2.1-alpha",
    compatible: false,
    players: 1,
    maxPlayers: 8,
    hostName: "Ryder",
    worldName: "the-introduction",
    world: "ready",
    revision: 7,
    savedAt: now() - 5 * 86400,
    savedBy: "Ryder",
    autosave: false,
    password: false,
  },
};

let settings: Settings = {
  nickname: "CJ",
  gameDir: "C:\\Games\\GTA San Andreas",
  closeOnLaunch: true,
  reducedEffects: false,
  selectedServer: "lan",
  servers: [
    { id: "lan", name: "Grove Street crew", address: "192.168.1.20:6767", password: "", favorite: true, lastPlayed: now() - 86400 },
    { id: "net", name: "Weekend world", address: "coop.example.net:6767", password: "", favorite: false, lastPlayed: null },
    { id: "old", name: "Old save", address: "10.0.0.5:7777", password: "", favorite: false, lastPlayed: now() - 30 * 86400 },
    { id: "down", name: "Ryder's PC", address: "10.0.0.9:6767", password: "", favorite: false, lastPlayed: null },
  ],
};

let key: BetaKey = { machineId: "7F3A9C21", command: "/gen 7F3A9C21", key: "a7Kd2Qx9Lm", valid: true };

const game: GameStatus = { dir: settings.gameDir, exe: "ok", modInstalled: true, missingFiles: [] };

const previews = import.meta.glob<string>("../../preview-art/*.{jpg,jpeg,png,webp}", {
  eager: true,
  query: "?url",
  import: "default",
});

function placeholder(sky: string, ground: string, ink: string, seed: number): string {
  const canvas = document.createElement("canvas");
  canvas.width = 640;
  canvas.height = 480;
  const c = canvas.getContext("2d");
  if (!c) {
    return "";
  }
  c.fillStyle = sky;
  c.fillRect(0, 0, 640, 480);
  c.fillStyle = ground;
  for (let x = 0, i = seed; x < 640; i++) {
    const w = 40 + ((i * 37) % 70);
    const h = 90 + ((i * 53) % 150);
    c.fillRect(x, 360 - h, w, h);
    x += w + ((i * 11) % 18);
  }
  c.fillRect(0, 360, 640, 120);
  c.fillStyle = ink;
  c.fillRect(380, 150, 150, 330);
  return canvas.toDataURL("image/png");
}

function previewArt(): ArtImage[] {
  const urls = Object.values(previews);
  const list =
    urls.length > 0
      ? urls
      : [placeholder("#e3dccb", "#c9b994", "#3b3a30", 1), placeholder("#eef0d0", "#9aa592", "#c8662e", 2)];
  return list.map((url, index) => ({ name: `preview ${index + 1}`, url }));
}

const delay = <T>(value: T, ms = 240) => new Promise<T>((resolve) => setTimeout(() => resolve(value), ms));

export function mockBackend(): Backend {
  const params = new URLSearchParams(location.search);
  if (params.has("fresh")) {
    settings = { ...settings, nickname: "", servers: [], selectedServer: null };
    key = { ...key, key: "", valid: false };
    game.exe = "missing";
    game.modInstalled = false;
    game.missingFiles = ["gta_sa.exe", "CoopAndreasSA.dll", "eax.dll"];
  }

  return {
    appInfo: () => delay({ version: "0.3.0-alpha" }),
    loadSettings: () => delay(structuredClone(settings)),
    saveSettings: async (next) => {
      settings = structuredClone(next);
      return delay(structuredClone(settings), 40);
    },
    queryServer: (address) =>
      delay(statuses[address] ?? { online: false, error: "No answer from the server" }, 300 + Math.random() * 500),
    detectGame: () => delay({ ...game }),
    gameArt: () => delay(game.exe === "missing" ? [] : previewArt(), 500),
    setGameDir: async (dir) => {
      game.dir = dir;
      game.exe = "ok";
      game.modInstalled = true;
      game.missingFiles = [];
      return delay({ ...game });
    },
    pickGameDir: () => delay("C:\\Program Files (x86)\\Rockstar Games\\GTA San Andreas"),
    betaKey: () => delay({ ...key }),
    setBetaKey: async (value) => {
      key = { ...key, key: value, valid: value.length === 10 };
      return delay({ ...key }, 80);
    },
    launch: () => delay(undefined, 900),
    openUrl: async (url) => {
      window.open(url, "_blank");
    },
    copyText: (text) => navigator.clipboard.writeText(text),
    minimize: async () => {},
    quit: async () => {},
  };
}
