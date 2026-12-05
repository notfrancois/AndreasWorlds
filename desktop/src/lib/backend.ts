import type { ArtImage, Backend } from "./types";

const isTauri = typeof window !== "undefined" && "__TAURI_INTERNALS__" in window;

async function tauriBackend(): Promise<Backend> {
  const { invoke } = await import("@tauri-apps/api/core");
  const { getCurrentWindow } = await import("@tauri-apps/api/window");
  const { open } = await import("@tauri-apps/plugin-dialog");
  const { openUrl } = await import("@tauri-apps/plugin-opener");

  return {
    appInfo: () => invoke("app_info"),
    loadSettings: () => invoke("load_settings"),
    saveSettings: (settings) => invoke("save_settings", { settings }),
    queryServer: (address) => invoke("query_server", { address }),
    detectGame: () => invoke("detect_game"),
    setGameDir: (dir) => invoke("set_game_dir", { dir }),
    gameArt: async () => {
      const entries = await invoke<{ name: string }[]>("game_art");
      const images: ArtImage[] = [];
      for (const [index, entry] of entries.entries()) {
        const bytes = await invoke<ArrayBuffer>("game_art_image", { index });
        images.push({ name: entry.name, url: URL.createObjectURL(new Blob([bytes], { type: "image/bmp" })) });
      }
      return images;
    },
    pickGameDir: async () => {
      const picked = await open({ directory: true, title: "Select your GTA San Andreas folder" });
      return typeof picked === "string" ? picked : null;
    },
    betaKey: () => invoke("beta_key"),
    setBetaKey: (key) => invoke("set_beta_key", { key }),
    launch: (serverId) => invoke("launch", { serverId }),
    openUrl: (url) => openUrl(url),
    copyText: (text) => navigator.clipboard.writeText(text),
    minimize: () => getCurrentWindow().minimize(),
    quit: () => invoke("quit"),
  };
}

export async function createBackend(): Promise<Backend> {
  if (isTauri) {
    return tauriBackend();
  }
  if (import.meta.env.DEV) {
    const { mockBackend } = await import("./mock");
    return mockBackend();
  }
  throw new Error("CoopAndreas Launcher must run inside its desktop shell.");
}
