use serde::{Deserialize, Serialize};
use std::fs;
use std::path::{Path, PathBuf};

const MAX_SERVERS: usize = 64;
const MAX_NAME: usize = 40;
const MAX_ADDRESS: usize = 80;
const MAX_NICKNAME: usize = 24;
const MAX_PASSWORD: usize = 32;

#[derive(Debug, Clone, Default, Serialize, Deserialize, PartialEq)]
#[serde(rename_all = "camelCase", default)]
pub struct ServerEntry {
    pub id: String,
    pub name: String,
    pub address: String,
    pub password: String,
    pub favorite: bool,
    pub last_played: Option<i64>,
}

#[derive(Debug, Clone, Serialize, Deserialize, PartialEq)]
#[serde(rename_all = "camelCase", default)]
pub struct Settings {
    pub nickname: String,
    pub game_dir: String,
    pub servers: Vec<ServerEntry>,
    pub selected_server: Option<String>,
    pub close_on_launch: bool,
    pub reduced_effects: bool,
}

impl Default for Settings {
    fn default() -> Self {
        Settings {
            nickname: String::new(),
            game_dir: String::new(),
            servers: Vec::new(),
            selected_server: None,
            close_on_launch: true,
            reduced_effects: false,
        }
    }
}

fn clip(text: &str, max: usize) -> String {
    text.trim().chars().take(max).collect()
}

pub fn is_valid_nickname(name: &str) -> bool {
    !name.is_empty()
        && name.len() <= MAX_NICKNAME
        && name
            .chars()
            .all(|c| c.is_ascii_alphanumeric() || c == '_' || c == '[' || c == ']')
}

pub fn is_valid_password(password: &str) -> bool {
    !password.is_empty() && password.len() <= MAX_PASSWORD && password.bytes().all(|b| (b'!'..=b'~').contains(&b))
}

impl Settings {
    pub fn sanitized(mut self) -> Settings {
        self.nickname = self
            .nickname
            .chars()
            .filter(|c| !c.is_control())
            .take(MAX_NICKNAME)
            .collect();
        let mut seen = std::collections::HashSet::new();
        self.servers = self
            .servers
            .into_iter()
            .filter(|server| !server.id.is_empty() && server.id.len() <= 64 && seen.insert(server.id.clone()))
            .map(|server| ServerEntry {
                name: clip(&server.name, MAX_NAME),
                address: clip(&server.address, MAX_ADDRESS),
                password: if is_valid_password(&server.password) {
                    server.password
                } else {
                    String::new()
                },
                ..server
            })
            .filter(|server| !server.name.is_empty() && !server.address.is_empty())
            .take(MAX_SERVERS)
            .collect();
        if let Some(selected) = &self.selected_server {
            if !self.servers.iter().any(|server| &server.id == selected) {
                self.selected_server = self.servers.first().map(|server| server.id.clone());
            }
        }
        self
    }

    pub fn server(&self, id: &str) -> Option<&ServerEntry> {
        self.servers.iter().find(|server| server.id == id)
    }

    pub fn server_mut(&mut self, id: &str) -> Option<&mut ServerEntry> {
        self.servers.iter_mut().find(|server| server.id == id)
    }
}

pub fn load(path: &Path) -> Settings {
    fs::read_to_string(path)
        .ok()
        .and_then(|text| serde_json::from_str::<Settings>(&text).ok())
        .unwrap_or_default()
        .sanitized()
}

pub fn save(path: &Path, settings: &Settings) -> Result<(), String> {
    if let Some(parent) = path.parent() {
        fs::create_dir_all(parent).map_err(|e| format!("Could not create {}: {e}", parent.display()))?;
    }
    let text = serde_json::to_string_pretty(settings).map_err(|e| e.to_string())?;
    let temp: PathBuf = path.with_extension("json.tmp");
    fs::write(&temp, text).map_err(|e| format!("Could not write settings: {e}"))?;
    fs::rename(&temp, path).map_err(|e| format!("Could not replace settings: {e}"))
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn fills_defaults_for_missing_fields() {
        let settings: Settings = serde_json::from_str(r#"{"nickname":"CJ"}"#).unwrap();
        assert!(settings.close_on_launch);
        assert!(settings.servers.is_empty());
    }

    #[test]
    fn sanitizes_untrusted_settings() {
        let server = |id: &str, name: &str| ServerEntry {
            id: id.into(),
            name: name.into(),
            address: "1.2.3.4:6767".into(),
            ..ServerEntry::default()
        };
        let settings = Settings {
            nickname: "C\u{7}J".into(),
            servers: vec![
                server("a", "  Grove  "),
                server("a", "dup"),
                server("", "no id"),
                server("b", ""),
            ],
            selected_server: Some("missing".into()),
            ..Settings::default()
        }
        .sanitized();
        assert_eq!(settings.nickname, "CJ");
        assert_eq!(settings.servers.len(), 1);
        assert_eq!(settings.servers[0].name, "Grove");
        assert_eq!(settings.selected_server.as_deref(), Some("a"));
    }

    #[test]
    fn checks_nicknames_like_the_client() {
        assert!(is_valid_nickname("CJ_[GSF]"));
        assert!(!is_valid_nickname(""));
        assert!(!is_valid_nickname("Big Smoke"));
        assert!(!is_valid_nickname("abcdefghijklmnopqrstuvwxy"));
    }

    #[test]
    fn checks_passwords_like_the_server() {
        assert!(is_valid_password("grove-st_92!"));
        assert!(is_valid_password(&"x".repeat(32)));
        assert!(!is_valid_password(""));
        assert!(!is_valid_password(&"x".repeat(33)));
        assert!(!is_valid_password("big smoke"));
        assert!(!is_valid_password("contraseña"));
    }

    #[test]
    fn drops_passwords_the_server_would_refuse() {
        let server = |password: &str| ServerEntry {
            id: "a".into(),
            name: "Grove".into(),
            address: "1.2.3.4:6767".into(),
            password: password.into(),
            ..ServerEntry::default()
        };
        let keep = Settings {
            servers: vec![server("ballas")],
            ..Settings::default()
        }
        .sanitized();
        assert_eq!(keep.servers[0].password, "ballas");
        let drop = Settings {
            servers: vec![server("two words")],
            ..Settings::default()
        }
        .sanitized();
        assert_eq!(drop.servers[0].password, "");
    }

    #[test]
    fn round_trips_through_disk() {
        let dir = std::env::temp_dir().join(format!("coop-launcher-test-{}", std::process::id()));
        let path = dir.join("launcher.json");
        let settings = Settings {
            nickname: "Sweet".into(),
            ..Settings::default()
        };
        save(&path, &settings).unwrap();
        assert_eq!(load(&path), settings);
        let _ = fs::remove_dir_all(dir);
    }
}
