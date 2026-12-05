#![cfg_attr(not(debug_assertions), windows_subsystem = "windows")]

mod art;
mod beta;
mod game;
mod launch;
mod query;
mod settings;

use serde::Serialize;
use settings::Settings;
use std::path::{Path, PathBuf};
use std::sync::Mutex;
use std::time::{SystemTime, UNIX_EPOCH};
use tauri::{AppHandle, Manager, State};

struct AppState {
    path: PathBuf,
    settings: Mutex<Settings>,
}

impl AppState {
    fn snapshot(&self) -> Settings {
        self.settings.lock().map(|guard| guard.clone()).unwrap_or_default()
    }

    fn update(&self, change: impl FnOnce(&mut Settings)) -> Result<Settings, String> {
        let mut guard = self
            .settings
            .lock()
            .map_err(|_| "Settings are unavailable.".to_string())?;
        change(&mut guard);
        settings::save(&self.path, &guard)?;
        Ok(guard.clone())
    }
}

#[derive(Serialize)]
struct AppInfo {
    version: &'static str,
}

#[tauri::command]
fn app_info() -> AppInfo {
    AppInfo {
        version: env!("COOPANDREAS_VERSION"),
    }
}

#[tauri::command]
fn load_settings(state: State<'_, AppState>) -> Settings {
    state.snapshot()
}

#[tauri::command]
fn save_settings(state: State<'_, AppState>, settings: Settings) -> Result<Settings, String> {
    state.update(|current| {
        let game_dir = std::mem::take(&mut current.game_dir);
        *current = Settings { game_dir, ..settings }.sanitized();
    })
}

#[tauri::command]
async fn query_server(address: String) -> query::ServerStatus {
    tauri::async_runtime::spawn_blocking(move || query::query(&address))
        .await
        .unwrap_or_else(|_| query::ServerStatus::offline("The server check was interrupted."))
}

#[tauri::command]
async fn detect_game(state: State<'_, AppState>) -> Result<game::GameStatus, String> {
    let stored = state.snapshot().game_dir;
    let status = tauri::async_runtime::spawn_blocking(move || game::detect(&stored))
        .await
        .map_err(|e| e.to_string())?;
    if status.exe != game::ExeState::Missing {
        let dir = status.dir.clone();
        state.update(|current| current.game_dir = dir)?;
    }
    Ok(status)
}

#[tauri::command]
fn set_game_dir(state: State<'_, AppState>, dir: String) -> Result<game::GameStatus, String> {
    let status = game::inspect(Path::new(dir.trim()));
    let stored = status.dir.clone();
    state.update(|current| current.game_dir = stored)?;
    Ok(status)
}

#[tauri::command]
async fn game_art(state: State<'_, AppState>) -> Result<Vec<art::ArtEntry>, String> {
    let dir = state.snapshot().game_dir;
    tauri::async_runtime::spawn_blocking(move || art::list(Path::new(&dir)))
        .await
        .map_err(|e| e.to_string())
}

#[tauri::command]
async fn game_art_image(state: State<'_, AppState>, index: usize) -> Result<tauri::ipc::Response, String> {
    let dir = state.snapshot().game_dir;
    let bmp = tauri::async_runtime::spawn_blocking(move || art::image(Path::new(&dir), index))
        .await
        .map_err(|e| e.to_string())??;
    Ok(tauri::ipc::Response::new(bmp))
}

#[tauri::command]
fn beta_key() -> Result<beta::BetaKey, String> {
    beta::load()
}

#[tauri::command]
fn set_beta_key(key: String) -> Result<beta::BetaKey, String> {
    beta::save(&key)
}

#[tauri::command]
async fn launch(state: State<'_, AppState>, server_id: String) -> Result<(), String> {
    let snapshot = state.snapshot();
    let id = server_id.clone();
    let plan = tauri::async_runtime::spawn_blocking(move || launch::plan(&snapshot, &id))
        .await
        .map_err(|e| e.to_string())??;
    launch::spawn(&plan)?;
    let now = SystemTime::now()
        .duration_since(UNIX_EPOCH)
        .map(|d| d.as_secs() as i64)
        .unwrap_or(0);
    state.update(|current| {
        if let Some(server) = current.server_mut(&server_id) {
            server.last_played = Some(now);
        }
        current.selected_server = Some(server_id.clone());
    })?;
    Ok(())
}

#[tauri::command]
fn quit(app: AppHandle) {
    app.exit(0);
}

fn main() {
    tauri::Builder::default()
        .plugin(tauri_plugin_dialog::init())
        .plugin(tauri_plugin_opener::init())
        .setup(|app| {
            let path = app.path().app_config_dir()?.join("launcher.json");
            let settings = settings::load(&path);
            app.manage(AppState {
                path,
                settings: Mutex::new(settings),
            });
            Ok(())
        })
        .invoke_handler(tauri::generate_handler![
            app_info,
            load_settings,
            save_settings,
            query_server,
            detect_game,
            set_game_dir,
            game_art,
            game_art_image,
            beta_key,
            set_beta_key,
            launch,
            quit
        ])
        .run(tauri::generate_context!())
        .expect("CoopAndreas Launcher failed to start");
}
