use serde::Serialize;
use std::io::ErrorKind;
use std::net::{SocketAddr, SocketAddrV4, ToSocketAddrs, UdpSocket};
use std::time::{Duration, Instant, SystemTime, UNIX_EPOCH};

pub const DEFAULT_PORT: u16 = 6767;
const REQUEST_MAGIC: &[u8; 8] = b"COOPANDQ";
const RESPONSE_MAGIC: &[u8; 8] = b"COOPANDR";
const REQUEST_SIZE: usize = 64;
const MAX_TEXT: usize = 32;
const FIXED_RESPONSE_SIZE: usize = 8 + 4 + 4 + 4 + 4 + 8;
const MAX_RESPONSE_SIZE: usize = FIXED_RESPONSE_SIZE + 3 * (1 + MAX_TEXT);
const TIMEOUT: Duration = Duration::from_millis(1600);
const RESEND_EVERY: Duration = Duration::from_millis(500);
const ERROR_CONNECTION_RESET: i32 = 10054;

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct QueryInfo {
    pub version: u32,
    pub players: u8,
    pub max_players: u8,
    pub world_status: u8,
    pub autosave: bool,
    pub password: bool,
    pub revision: u32,
    pub saved_at: i64,
    pub host_name: String,
    pub world_name: String,
    pub saved_by: String,
}

#[derive(Debug, Serialize)]
#[serde(rename_all = "camelCase")]
pub struct OnlineStatus {
    online: bool,
    ping: u32,
    version: String,
    compatible: bool,
    players: u8,
    max_players: u8,
    host_name: String,
    world_name: String,
    world: &'static str,
    revision: u32,
    saved_at: i64,
    saved_by: String,
    autosave: bool,
    password: bool,
}

#[derive(Debug, Serialize)]
pub struct OfflineStatus {
    online: bool,
    error: String,
}

#[derive(Debug, Serialize)]
#[serde(untagged)]
pub enum ServerStatus {
    Online(OnlineStatus),
    Offline(OfflineStatus),
}

impl ServerStatus {
    pub fn offline(error: impl Into<String>) -> Self {
        ServerStatus::Offline(OfflineStatus {
            online: false,
            error: error.into(),
        })
    }
}

pub fn pack_version(text: &str) -> u32 {
    let (numbers, stage) = text.split_once('-').unwrap_or((text, ""));
    let mut parts = numbers.split('.').map(|part| part.parse::<u32>().unwrap_or(0));
    let major = parts.next().unwrap_or(0);
    let minor = parts.next().unwrap_or(0);
    let patch = parts.next().unwrap_or(0);
    let stage = match stage {
        "" | "release" => 0,
        "alpha" => 1,
        "beta" => 2,
        _ => 3,
    };
    ((major & 0x1FF) << 23) | ((minor & 0x1FF) << 14) | ((patch & 0x3FF) << 4) | stage
}

pub fn unpack_version(packed: u32) -> String {
    let base = format!(
        "{}.{}.{}",
        (packed >> 23) & 0x1FF,
        (packed >> 14) & 0x1FF,
        (packed >> 4) & 0x3FF
    );
    match packed & 0x3 {
        0 => base,
        1 => format!("{base}-alpha"),
        2 => format!("{base}-beta"),
        _ => format!("{base}-rc"),
    }
}

pub fn write_request(nonce: u32) -> [u8; REQUEST_SIZE] {
    let mut request = [0u8; REQUEST_SIZE];
    request[..8].copy_from_slice(REQUEST_MAGIC);
    request[8..12].copy_from_slice(&nonce.to_le_bytes());
    request
}

pub fn read_response(data: &[u8]) -> Option<(u32, QueryInfo)> {
    if data.len() < FIXED_RESPONSE_SIZE + 3 || data.len() > MAX_RESPONSE_SIZE || &data[..8] != RESPONSE_MAGIC {
        return None;
    }
    let u32_at = |at: usize| u32::from_le_bytes(data[at..at + 4].try_into().unwrap());
    let nonce = u32_at(8);
    let mut info = QueryInfo {
        version: u32_at(12),
        players: data[16],
        max_players: data[17],
        world_status: data[18],
        autosave: data[19] & 1 != 0,
        password: data[19] & 2 != 0,
        revision: u32_at(20),
        saved_at: i64::from_le_bytes(data[24..32].try_into().unwrap()),
        host_name: String::new(),
        world_name: String::new(),
        saved_by: String::new(),
    };
    let mut at = FIXED_RESPONSE_SIZE;
    info.host_name = read_text(data, &mut at)?;
    info.world_name = read_text(data, &mut at)?;
    info.saved_by = read_text(data, &mut at)?;
    (at == data.len()).then_some((nonce, info))
}

fn read_text(data: &[u8], at: &mut usize) -> Option<String> {
    let length = *data.get(*at)? as usize;
    if length > MAX_TEXT || *at + 1 + length > data.len() {
        return None;
    }
    let text = String::from_utf8_lossy(&data[*at + 1..*at + 1 + length]).into_owned();
    *at += 1 + length;
    Some(text)
}

pub fn split_address(address: &str) -> Result<(String, u16), String> {
    let address = address.trim();
    let (host, port) = match address.rsplit_once(':') {
        Some((host, port)) => {
            let port = port.parse::<u16>().ok().filter(|port| *port != 0);
            (host, port.ok_or_else(|| format!("'{address}' has an invalid port"))?)
        }
        None => (address, DEFAULT_PORT),
    };
    if host.is_empty() || host.len() > 253 || !host.chars().all(|c| c.is_ascii_alphanumeric() || c == '.' || c == '-') {
        return Err(format!("'{address}' is not a valid server address"));
    }
    Ok((host.to_string(), port))
}

pub fn resolve(address: &str) -> Result<SocketAddrV4, String> {
    let (host, port) = split_address(address)?;
    (host.as_str(), port)
        .to_socket_addrs()
        .map_err(|_| format!("Could not find {host}. Check the address."))?
        .find_map(|candidate| match candidate {
            SocketAddr::V4(v4) => Some(v4),
            SocketAddr::V6(_) => None,
        })
        .ok_or_else(|| format!("{host} has no IPv4 address. The game only connects over IPv4."))
}

fn next_nonce(seed: u32, attempt: u32) -> u32 {
    seed.wrapping_mul(2654435761).wrapping_add(attempt.wrapping_mul(40503))
}

pub fn query(address: &str) -> ServerStatus {
    let target = match resolve(address) {
        Ok(target) => target,
        Err(error) => return ServerStatus::offline(error),
    };
    match exchange(target) {
        Ok((ping, info)) => describe(ping, info),
        Err(error) => ServerStatus::offline(error),
    }
}

fn exchange(target: SocketAddrV4) -> Result<(u32, QueryInfo), String> {
    let socket = UdpSocket::bind("0.0.0.0:0").map_err(|e| format!("Could not open a UDP socket: {e}"))?;
    socket
        .connect(target)
        .map_err(|e| format!("Could not reach {target}: {e}"))?;
    socket
        .set_read_timeout(Some(Duration::from_millis(120)))
        .map_err(|e| e.to_string())?;

    let seed = SystemTime::now()
        .duration_since(UNIX_EPOCH)
        .map(|d| d.subsec_nanos())
        .unwrap_or(7);
    let started = Instant::now();
    let mut sent: Vec<(u32, Instant)> = Vec::new();
    let mut buffer = [0u8; 512];

    while started.elapsed() < TIMEOUT {
        if sent.last().is_none_or(|(_, at)| at.elapsed() >= RESEND_EVERY) {
            let nonce = next_nonce(seed, sent.len() as u32);
            if socket.send(&write_request(nonce)).is_ok() {
                sent.push((nonce, Instant::now()));
            }
        }
        match socket.recv(&mut buffer) {
            Ok(size) => {
                if let Some((nonce, info)) = read_response(&buffer[..size]) {
                    if let Some((_, at)) = sent.iter().find(|(sent_nonce, _)| *sent_nonce == nonce) {
                        return Ok((at.elapsed().as_millis().min(9999) as u32, info));
                    }
                }
            }
            Err(e) if e.raw_os_error() == Some(ERROR_CONNECTION_RESET) => {
                return Err(format!("Nothing is listening on {target}. Is the server running?"));
            }
            Err(e) if matches!(e.kind(), ErrorKind::WouldBlock | ErrorKind::TimedOut) => {}
            Err(e) => return Err(format!("Could not reach {target}: {e}")),
        }
    }
    Err(format!(
        "No answer from {target}. The server may be off or an older version."
    ))
}

fn describe(ping: u32, info: QueryInfo) -> ServerStatus {
    let own = pack_version(env!("ANDREASWORLDS_VERSION"));
    ServerStatus::Online(OnlineStatus {
        online: true,
        ping,
        version: unpack_version(info.version),
        compatible: info.version == own,
        players: info.players,
        max_players: info.max_players,
        host_name: info.host_name,
        world_name: info.world_name,
        world: match info.world_status {
            0 => "ready",
            1 => "empty",
            _ => "unavailable",
        },
        revision: info.revision,
        saved_at: info.saved_at,
        saved_by: info.saved_by,
        autosave: info.autosave,
        password: info.password,
    })
}

#[cfg(test)]
mod tests {
    use super::*;

    const GOLDEN: &str =
        "434f4f50414e4452efbeadde04030201030800012a000000002733690000000002434a0764656661756c7405536d6f6b65";

    fn from_hex(hex: &str) -> Vec<u8> {
        (0..hex.len())
            .step_by(2)
            .map(|i| u8::from_str_radix(&hex[i..i + 2], 16).unwrap())
            .collect()
    }

    #[test]
    fn decodes_the_golden_response_shared_with_the_server_tests() {
        let (nonce, info) = read_response(&from_hex(GOLDEN)).expect("golden response");
        assert_eq!(nonce, 0xDEADBEEF);
        assert_eq!(info.version, 0x01020304);
        assert_eq!((info.players, info.max_players, info.world_status), (3, 8, 0));
        assert!(info.autosave);
        assert!(!info.password);
        assert_eq!((info.revision, info.saved_at), (42, 1764960000));
        assert_eq!(
            (
                info.host_name.as_str(),
                info.world_name.as_str(),
                info.saved_by.as_str()
            ),
            ("CJ", "default", "Smoke")
        );
    }

    #[test]
    fn reads_the_password_flag() {
        let mut locked = from_hex(GOLDEN);
        locked[19] = 3;
        let (_, info) = read_response(&locked).expect("locked response");
        assert!(info.autosave && info.password);
        locked[19] = 2;
        let (_, info) = read_response(&locked).expect("locked response");
        assert!(!info.autosave && info.password);
    }

    #[test]
    fn rejects_hostile_responses() {
        let golden = from_hex(GOLDEN);
        assert!(read_response(&golden[..golden.len() - 1]).is_none());
        let mut long_text = golden.clone();
        long_text[FIXED_RESPONSE_SIZE] = 200;
        assert!(read_response(&long_text).is_none());
        let mut trailing = golden.clone();
        trailing.push(0);
        assert!(read_response(&trailing).is_none());
        let mut magic = golden;
        magic[7] = b'Q';
        assert!(read_response(&magic).is_none());
    }

    #[test]
    fn writes_a_padded_request() {
        let request = write_request(0xA1B2C3D4);
        assert_eq!(request.len(), 64);
        assert_eq!(&request[..8], b"COOPANDQ");
        assert_eq!(&request[8..12], &[0xD4, 0xC3, 0xB2, 0xA1]);
        assert!(request[12..].iter().all(|byte| *byte == 0));
    }

    #[test]
    fn packs_versions_like_shared_semver() {
        let packed = pack_version("0.3.0-alpha");
        assert_eq!(packed, (3 << 14) | 1);
        assert_eq!(unpack_version(packed), "0.3.0-alpha");
        assert_eq!(unpack_version(pack_version("1.2.3")), "1.2.3");
    }

    #[test]
    fn splits_addresses() {
        assert_eq!(
            split_address("192.168.1.20:7777").unwrap(),
            ("192.168.1.20".into(), 7777)
        );
        assert_eq!(
            split_address(" coop.example.net ").unwrap(),
            ("coop.example.net".into(), DEFAULT_PORT)
        );
        assert!(split_address("host:0").is_err());
        assert!(split_address("host:99999").is_err());
        assert!(split_address("bad host:1").is_err());
        assert!(split_address(":6767").is_err());
    }
}
