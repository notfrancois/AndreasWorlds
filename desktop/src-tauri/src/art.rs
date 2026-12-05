use serde::Serialize;
use std::fs;
use std::path::Path;

const MAX_FILE: u64 = 64 * 1024 * 1024;
const MAX_TEXTURES: usize = 256;
const MIN_SIDE: u32 = 16;
const MAX_SIDE: u32 = 4096;
const FRAME_HEIGHT: u32 = 720;

const CHUNK_STRUCT: u32 = 0x01;
const CHUNK_TEXTURE_NATIVE: u32 = 0x15;
const CHUNK_TEX_DICTIONARY: u32 = 0x16;

const FOURCC_DXT1: u32 = 0x3154_5844;
const FOURCC_DXT3: u32 = 0x3354_5844;
const FOURCC_DXT5: u32 = 0x3554_5844;

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
enum Format {
    Dxt1,
    Dxt3,
    Dxt5,
    Bgra8888,
    Bgrx8888,
    Rgb565,
    Argb1555,
    Argb4444,
    Pal8,
}

#[derive(Debug, Clone)]
pub struct Texture<'a> {
    pub name: String,
    pub width: u32,
    pub height: u32,
    format: Format,
    data: &'a [u8],
    palette: &'a [u8],
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct Image {
    pub width: u32,
    pub height: u32,
    pub rgba: Vec<u8>,
}

#[derive(Debug, Clone, Serialize)]
pub struct ArtEntry {
    pub name: String,
}

struct Reader<'a> {
    data: &'a [u8],
    at: usize,
}

impl<'a> Reader<'a> {
    fn new(data: &'a [u8]) -> Self {
        Reader { data, at: 0 }
    }

    fn take(&mut self, count: usize) -> Option<&'a [u8]> {
        let data: &'a [u8] = self.data;
        let end = self.at.checked_add(count)?;
        let slice = data.get(self.at..end)?;
        self.at = end;
        Some(slice)
    }

    fn u8(&mut self) -> Option<u8> {
        self.take(1).map(|b| b[0])
    }

    fn u16(&mut self) -> Option<u16> {
        self.take(2).map(|b| u16::from_le_bytes([b[0], b[1]]))
    }

    fn u32(&mut self) -> Option<u32> {
        self.take(4).map(|b| u32::from_le_bytes([b[0], b[1], b[2], b[3]]))
    }

    fn chunk(&mut self) -> Option<(u32, Reader<'a>)> {
        let kind = self.u32()?;
        let size = self.u32()? as usize;
        self.u32()?;
        let body = self.take(size)?;
        Some((kind, Reader::new(body)))
    }
}

pub fn parse(file: &[u8]) -> Result<Vec<Texture<'_>>, String> {
    let mut top = Reader::new(file);
    let (kind, mut dictionary) = top.chunk().ok_or("The texture file is truncated.")?;
    if kind != CHUNK_TEX_DICTIONARY {
        return Err("This is not a texture dictionary.".into());
    }
    let (kind, mut info) = dictionary.chunk().ok_or("The texture file is truncated.")?;
    if kind != CHUNK_STRUCT {
        return Err("The texture dictionary has no header.".into());
    }
    let count = usize::from(info.u16().ok_or("The texture dictionary has no header.")?);

    let mut textures = Vec::new();
    for _ in 0..count.min(MAX_TEXTURES) {
        let Some((kind, mut native)) = dictionary.chunk() else {
            break;
        };
        if kind != CHUNK_TEXTURE_NATIVE {
            continue;
        }
        let texture = native
            .chunk()
            .filter(|(kind, _)| *kind == CHUNK_STRUCT)
            .and_then(|(_, body)| read_native(body));
        if let Some(texture) = texture {
            textures.push(texture);
        }
    }
    Ok(textures)
}

fn read_native(mut r: Reader<'_>) -> Option<Texture<'_>> {
    let platform = r.u32()?;
    r.take(4)?;
    let name = c_string(r.take(32)?);
    r.take(32)?;
    let raster = r.u32()?;
    let d3d = r.u32()?;
    let width = u32::from(r.u16()?);
    let height = u32::from(r.u16()?);
    r.take(3)?;
    let flags = r.u8()?;

    let format = match platform {
        9 => d3d9_format(raster, d3d, flags)?,
        8 => d3d8_format(raster, flags)?,
        _ => return None,
    };
    let palette: &[u8] = if format == Format::Pal8 { r.take(256 * 4)? } else { &[] };
    let size = r.u32()? as usize;
    let data = r.take(size)?;

    if !(MIN_SIDE..=MAX_SIDE).contains(&width) || !(MIN_SIDE..=MAX_SIDE).contains(&height) {
        return None;
    }
    if data.len() < required(format, width, height) {
        return None;
    }
    Some(Texture {
        name,
        width,
        height,
        format,
        data,
        palette,
    })
}

fn c_string(bytes: &[u8]) -> String {
    let end = bytes.iter().position(|&b| b == 0).unwrap_or(bytes.len());
    String::from_utf8_lossy(&bytes[..end]).to_ascii_lowercase()
}

fn d3d9_format(raster: u32, d3d: u32, flags: u8) -> Option<Format> {
    match d3d {
        FOURCC_DXT1 => Some(Format::Dxt1),
        FOURCC_DXT3 => Some(Format::Dxt3),
        FOURCC_DXT5 => Some(Format::Dxt5),
        _ if flags & 8 != 0 => None,
        _ => raster_format(raster),
    }
}

fn d3d8_format(raster: u32, compression: u8) -> Option<Format> {
    match compression {
        0 => raster_format(raster),
        1 => Some(Format::Dxt1),
        3 => Some(Format::Dxt3),
        _ => None,
    }
}

fn raster_format(raster: u32) -> Option<Format> {
    if raster & 0x2000 != 0 {
        return Some(Format::Pal8);
    }
    if raster & 0x4000 != 0 {
        return None;
    }
    match raster & 0x0F00 {
        0x0100 => Some(Format::Argb1555),
        0x0200 => Some(Format::Rgb565),
        0x0300 => Some(Format::Argb4444),
        0x0500 => Some(Format::Bgra8888),
        0x0600 => Some(Format::Bgrx8888),
        _ => None,
    }
}

fn required(format: Format, width: u32, height: u32) -> usize {
    let (w, h) = (width as usize, height as usize);
    let blocks = w.div_ceil(4) * h.div_ceil(4);
    match format {
        Format::Dxt1 => blocks * 8,
        Format::Dxt3 | Format::Dxt5 => blocks * 16,
        Format::Bgra8888 | Format::Bgrx8888 => w * h * 4,
        Format::Rgb565 | Format::Argb1555 | Format::Argb4444 => w * h * 2,
        Format::Pal8 => w * h,
    }
}

pub fn decode(texture: &Texture<'_>) -> Image {
    let (w, h) = (texture.width as usize, texture.height as usize);
    let mut rgba = vec![0u8; w * h * 4];
    match texture.format {
        Format::Dxt1 | Format::Dxt3 | Format::Dxt5 => decode_blocks(texture, &mut rgba),
        _ => {
            for (i, out) in rgba.chunks_exact_mut(4).enumerate() {
                out.copy_from_slice(&pixel(texture, i));
            }
        }
    }
    Image {
        width: texture.width,
        height: texture.height,
        rgba,
    }
}

fn pixel(t: &Texture<'_>, i: usize) -> [u8; 4] {
    let d = t.data;
    let word = |i: usize| u16::from_le_bytes([d[i * 2], d[i * 2 + 1]]);
    match t.format {
        Format::Bgra8888 => [d[i * 4 + 2], d[i * 4 + 1], d[i * 4], d[i * 4 + 3]],
        Format::Bgrx8888 => [d[i * 4 + 2], d[i * 4 + 1], d[i * 4], 255],
        Format::Rgb565 => rgb565(word(i)),
        Format::Argb1555 => {
            let v = word(i);
            let alpha = if v & 0x8000 != 0 { 255 } else { 0 };
            [expand5((v >> 10) & 31), expand5((v >> 5) & 31), expand5(v & 31), alpha]
        }
        Format::Argb4444 => {
            let v = word(i);
            [
                expand4((v >> 8) & 15),
                expand4((v >> 4) & 15),
                expand4(v & 15),
                expand4(v >> 12),
            ]
        }
        Format::Pal8 => {
            let p = usize::from(d[i]) * 4;
            [t.palette[p], t.palette[p + 1], t.palette[p + 2], t.palette[p + 3]]
        }
        Format::Dxt1 | Format::Dxt3 | Format::Dxt5 => [0, 0, 0, 255],
    }
}

fn decode_blocks(t: &Texture<'_>, rgba: &mut [u8]) {
    let (w, h) = (t.width as usize, t.height as usize);
    let block_size = if t.format == Format::Dxt1 { 8 } else { 16 };
    let across = w.div_ceil(4);
    let total = across * h.div_ceil(4);
    for (index, block) in t.data.chunks_exact(block_size).take(total).enumerate() {
        let (bx, by) = (index % across * 4, index / across * 4);
        let (alpha, color) = if block_size == 16 {
            (Some(&block[..8]), &block[8..])
        } else {
            (None, block)
        };
        let colors = block_colors(color, t.format == Format::Dxt1);
        let indices = u32::from_le_bytes([color[4], color[5], color[6], color[7]]);
        for k in 0..16 {
            let (x, y) = (bx + k % 4, by + k / 4);
            if x >= w || y >= h {
                continue;
            }
            let mut c = colors[((indices >> (2 * k)) & 3) as usize];
            if let Some(alpha) = alpha {
                c[3] = alpha_value(t.format, alpha, k);
            }
            let o = (y * w + x) * 4;
            rgba[o..o + 4].copy_from_slice(&c);
        }
    }
}

fn block_colors(block: &[u8], dxt1: bool) -> [[u8; 4]; 4] {
    let c0 = u16::from_le_bytes([block[0], block[1]]);
    let c1 = u16::from_le_bytes([block[2], block[3]]);
    let (a, b) = (rgb565(c0), rgb565(c1));
    let mix = |wa: u16, wb: u16| {
        let channel = |i: usize| ((u16::from(a[i]) * wa + u16::from(b[i]) * wb) / (wa + wb)) as u8;
        [channel(0), channel(1), channel(2), 255]
    };
    if c0 > c1 || !dxt1 {
        [a, b, mix(2, 1), mix(1, 2)]
    } else {
        [a, b, mix(1, 1), [0, 0, 0, 0]]
    }
}

fn alpha_value(format: Format, a: &[u8], k: usize) -> u8 {
    if format == Format::Dxt3 {
        return expand4(u16::from(a[k / 2] >> (4 * (k % 2))) & 15);
    }
    let (a0, a1) = (u32::from(a[0]), u32::from(a[1]));
    let bits = a[2..8].iter().rev().fold(0u64, |acc, &b| (acc << 8) | u64::from(b));
    let code = ((bits >> (3 * k)) & 7) as u32;
    let value = match code {
        0 => a0,
        1 => a1,
        c if a0 > a1 => ((8 - c) * a0 + (c - 1) * a1) / 7,
        6 => 0,
        7 => 255,
        c => ((6 - c) * a0 + (c - 1) * a1) / 5,
    };
    value as u8
}

fn expand4(v: u16) -> u8 {
    ((v << 4) | v) as u8
}

fn expand5(v: u16) -> u8 {
    ((v << 3) | (v >> 2)) as u8
}

fn expand6(v: u16) -> u8 {
    ((v << 2) | (v >> 4)) as u8
}

fn rgb565(v: u16) -> [u8; 4] {
    [expand5((v >> 11) & 31), expand6((v >> 5) & 63), expand5(v & 31), 255]
}

pub fn to_frame(image: &Image) -> Image {
    let out_h = image.height.min(FRAME_HEIGHT);
    let out_w = out_h * 4 / 3;
    let (sw, sh) = (image.width as usize, image.height as usize);
    let (dw, dh) = (out_w as usize, out_h as usize);
    let mut rgba = vec![0u8; dw * dh * 4];
    for dy in 0..dh {
        let y0 = dy * sh / dh;
        let y1 = ((dy + 1) * sh / dh).max(y0 + 1);
        for dx in 0..dw {
            let x0 = dx * sw / dw;
            let x1 = ((dx + 1) * sw / dw).max(x0 + 1);
            let mut sum = [0u32; 4];
            for y in y0..y1 {
                for x in x0..x1 {
                    let o = (y * sw + x) * 4;
                    for (s, v) in sum.iter_mut().zip(&image.rgba[o..o + 4]) {
                        *s += u32::from(*v);
                    }
                }
            }
            let n = ((y1 - y0) * (x1 - x0)) as u32;
            let o = (dy * dw + dx) * 4;
            for (d, s) in rgba[o..o + 4].iter_mut().zip(sum) {
                *d = (s / n) as u8;
            }
        }
    }
    Image {
        width: out_w,
        height: out_h,
        rgba,
    }
}

pub fn to_bmp(image: &Image) -> Vec<u8> {
    let (w, h) = (image.width as usize, image.height as usize);
    let row = (w * 3).next_multiple_of(4);
    let pixels = row * h;
    let mut out = Vec::with_capacity(54 + pixels);
    out.extend_from_slice(b"BM");
    out.extend_from_slice(&((54 + pixels) as u32).to_le_bytes());
    out.extend_from_slice(&0u32.to_le_bytes());
    out.extend_from_slice(&54u32.to_le_bytes());
    out.extend_from_slice(&40u32.to_le_bytes());
    out.extend_from_slice(&(w as i32).to_le_bytes());
    out.extend_from_slice(&(h as i32).to_le_bytes());
    out.extend_from_slice(&1u16.to_le_bytes());
    out.extend_from_slice(&24u16.to_le_bytes());
    out.extend_from_slice(&0u32.to_le_bytes());
    out.extend_from_slice(&(pixels as u32).to_le_bytes());
    out.extend_from_slice(&2835i32.to_le_bytes());
    out.extend_from_slice(&2835i32.to_le_bytes());
    out.extend_from_slice(&0u32.to_le_bytes());
    out.extend_from_slice(&0u32.to_le_bytes());
    for y in (0..h).rev() {
        let start = out.len();
        for px in image.rgba[y * w * 4..(y + 1) * w * 4].chunks_exact(4) {
            out.extend_from_slice(&[px[2], px[1], px[0]]);
        }
        out.resize(start + row, 0);
    }
    out
}

fn order(name: &str) -> Option<u32> {
    if name.starts_with("title_pc") {
        return Some(0);
    }
    let number: u32 = name.strip_prefix("loadsc")?.parse().ok()?;
    (number > 0).then_some(number)
}

pub fn select<'a>(textures: Vec<Texture<'a>>) -> Vec<Texture<'a>> {
    let mut ranked: Vec<(u32, Texture<'a>)> = textures
        .into_iter()
        .filter_map(|t| order(&t.name).map(|rank| (rank, t)))
        .collect();
    ranked.sort_by_key(|(rank, _)| *rank);
    ranked.dedup_by_key(|(rank, _)| *rank);
    ranked.into_iter().map(|(_, t)| t).collect()
}

fn read_file(game_dir: &Path) -> Option<Vec<u8>> {
    if game_dir.as_os_str().is_empty() {
        return None;
    }
    let path = game_dir.join("models").join("txd").join("loadscs.txd");
    let size = fs::metadata(&path).ok()?.len();
    if size > MAX_FILE {
        return None;
    }
    fs::read(path).ok()
}

pub fn list(game_dir: &Path) -> Vec<ArtEntry> {
    let Some(file) = read_file(game_dir) else {
        return Vec::new();
    };
    parse(&file)
        .map(select)
        .unwrap_or_default()
        .into_iter()
        .map(|t| ArtEntry { name: t.name })
        .collect()
}

pub fn image(game_dir: &Path, index: usize) -> Result<Vec<u8>, String> {
    let file = read_file(game_dir).ok_or("The game artwork is not available.")?;
    let textures = select(parse(&file)?);
    let texture = textures.get(index).ok_or("That artwork does not exist.")?;
    Ok(to_bmp(&to_frame(&decode(texture))))
}

#[cfg(test)]
mod tests;
