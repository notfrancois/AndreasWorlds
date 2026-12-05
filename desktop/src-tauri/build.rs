use std::fs;

const CONFIG_HEADER: &str = "../../shared/config.h";

fn main() {
    println!("cargo:rerun-if-changed={CONFIG_HEADER}");
    let header = fs::read_to_string(CONFIG_HEADER).expect("shared/config.h must be readable");
    let version = header
        .lines()
        .find_map(|line| line.trim().strip_prefix("#define COOPANDREAS_VERSION "))
        .map(|value| value.trim().trim_matches('"').to_string())
        .expect("shared/config.h must define COOPANDREAS_VERSION");
    println!("cargo:rustc-env=COOPANDREAS_VERSION={version}");
    tauri_build::build();
}
