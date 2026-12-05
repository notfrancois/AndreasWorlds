use crate::game::{self, GAME_EXE};
use crate::settings::{is_valid_nickname, is_valid_password, Settings};
use crate::{beta, query};
use std::path::Path;
use std::process::Command;

pub struct LaunchPlan {
    pub dir: String,
    pub args: Vec<String>,
}

pub fn plan(settings: &Settings, server_id: &str) -> Result<LaunchPlan, String> {
    let server = settings
        .server(server_id)
        .ok_or("That server is no longer in your list.")?;
    if !is_valid_nickname(&settings.nickname) {
        return Err("Pick a nickname with letters, digits, _ [ or ] (up to 24).".into());
    }
    if !server.password.is_empty() && !is_valid_password(&server.password) {
        return Err("The saved password for this server is not valid. Edit the server to fix it.".into());
    }

    let status = game::inspect(Path::new(&settings.game_dir));
    if !status.can_launch() {
        return Err("The game folder is not ready. Open settings to fix it.".into());
    }

    let key = beta::load()?;
    if !key.is_valid() {
        return Err("Your beta key does not match this PC. Check it in settings.".into());
    }

    let endpoint = query::resolve(&server.address)?;
    let mut args: Vec<String> = vec![
        "--coop".into(),
        "-id".into(),
        key.machine_id().into(),
        "-serial".into(),
        key.key().into(),
        "-connect".into(),
        endpoint.to_string(),
        "-nick".into(),
        settings.nickname.clone(),
    ];
    if !server.password.is_empty() {
        args.push("-password".into());
        args.push(server.password.clone());
    }
    Ok(LaunchPlan {
        dir: settings.game_dir.clone(),
        args,
    })
}

pub fn spawn(plan: &LaunchPlan) -> Result<(), String> {
    let dir = Path::new(&plan.dir);
    Command::new(dir.join(GAME_EXE))
        .current_dir(dir)
        .args(&plan.args)
        .spawn()
        .map(drop)
        .map_err(|error| match error.raw_os_error() {
            Some(2) | Some(3) => "gta_sa.exe is gone from the game folder.".to_string(),
            Some(5) | Some(740) => {
                "Windows needs administrator rights to start the game. Run the launcher as administrator.".to_string()
            }
            Some(32) | Some(33) => "San Andreas is already running. Close it first.".to_string(),
            Some(193) => "gta_sa.exe is damaged or not a Windows program.".to_string(),
            Some(1223) => "The launch was cancelled at the Windows prompt.".to_string(),
            _ => format!("Could not start San Andreas: {error}"),
        })
}
