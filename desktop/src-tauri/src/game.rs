use serde::Serialize;
use std::fs;
use std::path::{Path, PathBuf};

pub const GAME_EXE: &str = "gta_sa.exe";
const STEAM_EXE: &str = "gta-sa.exe";
const US_10_SIZE: u64 = 14_383_616;
const MOD_FILES: [&str; 3] = ["CoopAndreasSA.dll", "eax.dll", "eax_orig.dll"];

#[derive(Debug, Clone, Copy, Serialize, PartialEq, Eq)]
#[serde(rename_all = "lowercase")]
pub enum ExeState {
    Ok,
    Missing,
    Steam,
    Unknown,
}

#[derive(Debug, Clone, Serialize)]
#[serde(rename_all = "camelCase")]
pub struct GameStatus {
    pub dir: String,
    pub exe: ExeState,
    pub mod_installed: bool,
    pub missing_files: Vec<String>,
}

impl GameStatus {
    pub fn can_launch(&self) -> bool {
        matches!(self.exe, ExeState::Ok | ExeState::Unknown) && self.mod_installed
    }

    fn score(&self) -> u8 {
        let exe = match self.exe {
            ExeState::Ok => 3,
            ExeState::Unknown => 2,
            ExeState::Steam => 1,
            ExeState::Missing => 0,
        };
        exe * 2 + u8::from(self.mod_installed)
    }
}

pub fn inspect(dir: &Path) -> GameStatus {
    let exe = match fs::metadata(dir.join(GAME_EXE)) {
        Ok(meta) if meta.is_file() && meta.len() == US_10_SIZE => ExeState::Ok,
        Ok(meta) if meta.is_file() => ExeState::Unknown,
        _ if dir.join(STEAM_EXE).is_file() => ExeState::Steam,
        _ => ExeState::Missing,
    };
    let missing_files: Vec<String> = MOD_FILES
        .iter()
        .filter(|file| !dir.join(file).is_file())
        .map(|file| file.to_string())
        .collect();
    GameStatus {
        dir: dir.display().to_string(),
        exe,
        mod_installed: missing_files.is_empty(),
        missing_files,
    }
}

#[cfg(windows)]
fn registry_dirs() -> Vec<PathBuf> {
    use winreg::enums::HKEY_LOCAL_MACHINE;
    use winreg::RegKey;

    let machine = RegKey::predef(HKEY_LOCAL_MACHINE);
    [
        "SOFTWARE\\WOW6432Node\\Rockstar Games\\GTA San Andreas\\Installation",
        "SOFTWARE\\Rockstar Games\\GTA San Andreas\\Installation",
    ]
    .iter()
    .filter_map(|path| machine.open_subkey(path).ok())
    .filter_map(|key| key.get_value::<String, _>("ExePath").ok())
    .filter_map(|exe| {
        PathBuf::from(exe.trim().trim_matches('"'))
            .parent()
            .map(Path::to_path_buf)
    })
    .collect()
}

#[cfg(not(windows))]
fn registry_dirs() -> Vec<PathBuf> {
    Vec::new()
}

fn candidates(stored: &str) -> Vec<PathBuf> {
    let mut dirs = Vec::new();
    if !stored.is_empty() {
        dirs.push(PathBuf::from(stored));
    }
    if let Some(dir) = std::env::current_exe()
        .ok()
        .and_then(|exe| exe.parent().map(Path::to_path_buf))
    {
        dirs.push(dir);
    }
    dirs.extend(registry_dirs());
    for root in ["C:\\Program Files (x86)", "C:\\Program Files", "C:\\Games", "D:\\Games"] {
        dirs.push(Path::new(root).join("Rockstar Games").join("GTA San Andreas"));
        dirs.push(Path::new(root).join("GTA San Andreas"));
    }
    dirs
}

pub fn detect(stored: &str) -> GameStatus {
    let mut best: Option<GameStatus> = None;
    for dir in candidates(stored) {
        let status = inspect(&dir);
        if status.score() == 7 {
            return status;
        }
        if best.as_ref().is_none_or(|current| status.score() > current.score()) {
            best = Some(status);
        }
    }
    match best {
        Some(status) if status.score() > 0 => status,
        _ => inspect(Path::new(stored)),
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    fn temp_dir(name: &str) -> PathBuf {
        let dir = std::env::temp_dir().join(format!("coop-game-test-{}-{name}", std::process::id()));
        let _ = fs::remove_dir_all(&dir);
        fs::create_dir_all(&dir).unwrap();
        dir
    }

    #[test]
    fn reports_a_missing_game() {
        let dir = temp_dir("empty");
        let status = inspect(&dir);
        assert_eq!(status.exe, ExeState::Missing);
        assert_eq!(status.missing_files.len(), 3);
        assert!(!status.can_launch());
        let _ = fs::remove_dir_all(dir);
    }

    #[test]
    fn spots_steam_and_unknown_builds() {
        let dir = temp_dir("steam");
        fs::write(dir.join(STEAM_EXE), b"x").unwrap();
        assert_eq!(inspect(&dir).exe, ExeState::Steam);
        fs::write(dir.join(GAME_EXE), b"not the real exe").unwrap();
        for file in MOD_FILES {
            fs::write(dir.join(file), b"x").unwrap();
        }
        let status = inspect(&dir);
        assert_eq!(status.exe, ExeState::Unknown);
        assert!(status.mod_installed && status.can_launch());
        let _ = fs::remove_dir_all(dir);
    }
}
