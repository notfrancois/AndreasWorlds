use md5::{Digest, Md5};
use serde::Serialize;

pub const KEY_LENGTH: usize = 10;

#[derive(Debug, Serialize)]
#[serde(rename_all = "camelCase")]
pub struct BetaKey {
    machine_id: String,
    command: String,
    key: String,
    valid: bool,
}

impl BetaKey {
    pub fn machine_id(&self) -> &str {
        &self.machine_id
    }

    pub fn key(&self) -> &str {
        &self.key
    }

    pub fn is_valid(&self) -> bool {
        self.valid
    }
}

pub fn machine_id_from_pcid(pcid: &str) -> String {
    let digest = Md5::digest(pcid.as_bytes());
    digest[..4].iter().map(|byte| format!("{byte:02X}")).collect()
}

fn classify(value: i32) -> u8 {
    match value % 3 {
        0 => b'0' + (value % 10) as u8,
        1 => b'a' + (value % 26) as u8,
        _ => b'A' + (value % 26) as u8,
    }
}

pub fn expected_key(machine_id: &str) -> String {
    let id: Vec<i32> = machine_id.bytes().map(i32::from).collect();
    let length = id.len();
    if length < 2 {
        return String::new();
    }

    let mut out: Vec<u8> = Vec::with_capacity(KEY_LENGTH);
    let mut i = 0;
    while i < length - 1 {
        let value = (id[i] + id[i + 1] + id[length - 1 - i]) % 256;
        out.push(classify(value));
        i += 2;
    }

    let half = out.len() / 2;
    let mut i = 1;
    while i < length - 1 && out.len() < KEY_LENGTH {
        let mut value = id[i] + id[i + 1] + id[length - 1 - i];
        let pick = out[value as usize % out.len()];
        value += i32::from(out[i / 2]) + i32::from(out[half]) + i32::from(pick);
        out.push(classify(value));
        i += 1;
    }

    String::from_utf8(out).unwrap_or_default()
}

pub fn clean_key(key: &str) -> Result<String, String> {
    let key = key.trim();
    if key.len() > KEY_LENGTH || !key.chars().all(|c| c.is_ascii_alphanumeric()) {
        return Err("A beta key is up to 10 letters and digits.".into());
    }
    Ok(key.to_string())
}

pub fn describe(machine_id: String, key: String) -> BetaKey {
    let valid = !key.is_empty() && expected_key(&machine_id) == key;
    BetaKey {
        command: format!("/gen {machine_id}"),
        machine_id,
        key,
        valid,
    }
}

#[cfg(windows)]
mod store {
    use winreg::enums::HKEY_CURRENT_USER;
    use winreg::RegKey;

    const KEY_PATH: &str = "Software\\CoopAndreas";

    fn open() -> Result<RegKey, String> {
        RegKey::predef(HKEY_CURRENT_USER)
            .create_subkey(KEY_PATH)
            .map(|(key, _)| key)
            .map_err(|e| format!("Could not open the CoopAndreas registry key: {e}"))
    }

    pub fn read(field: &str) -> Option<String> {
        open().ok()?.get_value::<String, _>(field).ok()
    }

    pub fn write(field: &str, value: &str) -> Result<(), String> {
        open()?
            .set_value(field, &value)
            .map_err(|e| format!("Could not save {field}: {e}"))
    }
}

#[cfg(not(windows))]
mod store {
    pub fn read(_field: &str) -> Option<String> {
        None
    }

    pub fn write(_field: &str, _value: &str) -> Result<(), String> {
        Err("The beta key is only stored on Windows.".into())
    }
}

fn pcid() -> Result<String, String> {
    if let Some(existing) = store::read("pcid").filter(|value| !value.is_empty()) {
        return Ok(existing);
    }
    let created = uuid::Uuid::new_v4().hyphenated().to_string().to_uppercase();
    store::write("pcid", &created)?;
    Ok(created)
}

pub fn load() -> Result<BetaKey, String> {
    let machine_id = machine_id_from_pcid(&pcid()?);
    let key = store::read("Serialkey").unwrap_or_default();
    Ok(describe(machine_id, key))
}

pub fn save(key: &str) -> Result<BetaKey, String> {
    let key = clean_key(key)?;
    store::write("Serialkey", &key)?;
    load()
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn matches_the_client_serial_check() {
        assert_eq!(expected_key("7F3A9C21"), "439n0L3rw0");
        assert_eq!(expected_key("00000000"), "44440K0K00");
        assert_eq!(expected_key("DEADBEEF"), "7uVa1X9oeo");
        assert_eq!(expected_key(""), "");
    }

    #[test]
    fn derives_the_machine_id_like_the_old_launcher() {
        assert_eq!(machine_id_from_pcid("DEADCODE-AAAA-BBBB-CCCC-123456123456"), "5AA0FF97");
    }

    #[test]
    fn validates_keys() {
        assert!(describe("7F3A9C21".into(), "439n0L3rw0".into()).is_valid());
        assert!(!describe("7F3A9C21".into(), "439n0L3rw1".into()).is_valid());
        assert!(!describe("7F3A9C21".into(), String::new()).is_valid());
        assert!(clean_key(" abc123 ").is_ok());
        assert!(clean_key("way-too-long-key").is_err());
        assert!(clean_key("bad key").is_err());
    }
}
