use super::*;

fn chunk(kind: u32, body: &[u8]) -> Vec<u8> {
    let mut out = Vec::new();
    out.extend_from_slice(&kind.to_le_bytes());
    out.extend_from_slice(&(body.len() as u32).to_le_bytes());
    out.extend_from_slice(&0x1803_FFFFu32.to_le_bytes());
    out.extend_from_slice(body);
    out
}

struct Spec<'a> {
    name: &'a str,
    raster: u32,
    d3d: u32,
    width: u16,
    height: u16,
    flags: u8,
    data: Vec<u8>,
}

fn native(spec: &Spec<'_>) -> Vec<u8> {
    let mut body = Vec::new();
    body.extend_from_slice(&9u32.to_le_bytes());
    body.extend_from_slice(&0x1102u32.to_le_bytes());
    let mut name = [0u8; 32];
    name[..spec.name.len()].copy_from_slice(spec.name.as_bytes());
    body.extend_from_slice(&name);
    body.extend_from_slice(&[0u8; 32]);
    body.extend_from_slice(&spec.raster.to_le_bytes());
    body.extend_from_slice(&spec.d3d.to_le_bytes());
    body.extend_from_slice(&spec.width.to_le_bytes());
    body.extend_from_slice(&spec.height.to_le_bytes());
    body.extend_from_slice(&[32, 1, 4, spec.flags]);
    body.extend_from_slice(&(spec.data.len() as u32).to_le_bytes());
    body.extend_from_slice(&spec.data);
    let mut inner = chunk(CHUNK_STRUCT, &body);
    inner.extend(chunk(0x03, &[]));
    chunk(CHUNK_TEXTURE_NATIVE, &inner)
}

fn txd(specs: &[Spec<'_>]) -> Vec<u8> {
    let mut header = Vec::new();
    header.extend_from_slice(&(specs.len() as u16).to_le_bytes());
    header.extend_from_slice(&2u16.to_le_bytes());
    let mut body = chunk(CHUNK_STRUCT, &header);
    for spec in specs {
        body.extend(native(spec));
    }
    chunk(CHUNK_TEX_DICTIONARY, &body)
}

fn solid_8888(name: &str, side: u16, bgra: [u8; 4]) -> Spec<'_> {
    Spec {
        name,
        raster: 0x0500,
        d3d: 21,
        width: side,
        height: side,
        flags: 1,
        data: bgra.repeat(usize::from(side) * usize::from(side)),
    }
}

#[test]
fn decodes_8888_as_rgba() {
    let file = txd(&[solid_8888("loadsc1", 16, [10, 20, 30, 40])]);
    let textures = parse(&file).unwrap();
    assert_eq!(textures.len(), 1);
    assert_eq!(textures[0].name, "loadsc1");
    let image = decode(&textures[0]);
    assert_eq!((image.width, image.height), (16, 16));
    assert_eq!(&image.rgba[..4], &[30, 20, 10, 40]);
}

#[test]
fn decodes_dxt1_blocks() {
    let mut data = Vec::new();
    for i in 0..16 {
        let indices: u32 = if i % 2 == 0 { 0 } else { 0x5555_5555 };
        data.extend_from_slice(&0xF800u16.to_le_bytes());
        data.extend_from_slice(&0x001Fu16.to_le_bytes());
        data.extend_from_slice(&indices.to_le_bytes());
    }
    let spec = Spec {
        name: "title_pc_us",
        raster: 0x0200,
        d3d: FOURCC_DXT1,
        width: 16,
        height: 16,
        flags: 8,
        data,
    };
    let file = txd(&[spec]);
    let textures = parse(&file).unwrap();
    let image = decode(&textures[0]);
    assert_eq!(&image.rgba[..4], &[255, 0, 0, 255]);
    let second_block = 4 * 4;
    assert_eq!(&image.rgba[second_block..second_block + 4], &[0, 0, 255, 255]);
}

#[test]
fn decodes_dxt5_alpha_ramp() {
    let high = [200u8, 100, 0x01, 0x04, 0, 0, 0, 0];
    assert_eq!(alpha_value(Format::Dxt5, &high, 0), 100);
    assert_eq!(alpha_value(Format::Dxt5, &high, 1), 200);
    assert_eq!(alpha_value(Format::Dxt5, &high, 2), 200);
    assert_eq!(alpha_value(Format::Dxt5, &high, 3), 185);
    let low = [100u8, 200, 0xF6, 0x01, 0, 0, 0, 0];
    assert_eq!(alpha_value(Format::Dxt5, &low, 0), 0);
    assert_eq!(alpha_value(Format::Dxt5, &low, 1), 0);
    assert_eq!(alpha_value(Format::Dxt5, &low, 2), 255);
    assert_eq!(alpha_value(Format::Dxt5, &low, 3), 100);
}

#[test]
fn keeps_loading_screens_in_game_order() {
    let names = [
        "eax",
        "loadsc2",
        "title_pc_us",
        "loadsc0",
        "loadsc10",
        "title_pc_eu",
        "loadsc1",
        "nvidia",
    ];
    let specs: Vec<Spec<'_>> = names.iter().map(|n| solid_8888(n, 16, [0, 0, 0, 255])).collect();
    let file = txd(&specs);
    let picked: Vec<String> = select(parse(&file).unwrap()).into_iter().map(|t| t.name).collect();
    assert_eq!(picked, ["title_pc_us", "loadsc1", "loadsc2", "loadsc10"]);
}

#[test]
fn skips_truncated_and_tiny_textures() {
    let mut short = solid_8888("loadsc1", 16, [0, 0, 0, 255]);
    short.data.truncate(100);
    let tiny = solid_8888("loadsc2", 8, [0, 0, 0, 255]);
    let file = txd(&[short, tiny, solid_8888("loadsc3", 16, [0, 0, 0, 255])]);
    let names: Vec<String> = parse(&file).unwrap().into_iter().map(|t| t.name).collect();
    assert_eq!(names, ["loadsc3"]);
}

#[test]
fn rejects_garbage_without_panicking() {
    assert!(parse(&[]).is_err());
    assert!(parse(&[0x16, 0, 0, 0, 0xFF, 0xFF, 0xFF, 0x7F, 0, 0, 0, 0]).is_err());
    assert!(parse(&chunk(0x10, &[1, 2, 3])).is_err());
    let mut file = txd(&[solid_8888("loadsc1", 16, [0, 0, 0, 255])]);
    file.truncate(file.len() - 10);
    assert!(parse(&file).is_err());
}

#[test]
fn frames_art_at_four_by_three() {
    let image = Image {
        width: 16,
        height: 16,
        rgba: [9, 8, 7, 255].repeat(256),
    };
    let framed = to_frame(&image);
    assert_eq!((framed.width, framed.height), (21, 16));
    assert!(framed.rgba.chunks_exact(4).all(|px| px == [9, 8, 7, 255]));
}

#[test]
fn writes_a_padded_bottom_up_bmp() {
    let image = Image {
        width: 3,
        height: 2,
        rgba: vec![
            1, 2, 3, 255, 1, 2, 3, 255, 1, 2, 3, 255, 4, 5, 6, 255, 4, 5, 6, 255, 4, 5, 6, 255,
        ],
    };
    let bmp = to_bmp(&image);
    assert_eq!(bmp.len(), 54 + 12 * 2);
    assert_eq!(&bmp[..2], b"BM");
    assert_eq!(u32::from_le_bytes([bmp[2], bmp[3], bmp[4], bmp[5]]), 78);
    assert_eq!(&bmp[54..57], &[6, 5, 4]);
    assert_eq!(&bmp[66..69], &[3, 2, 1]);
}
