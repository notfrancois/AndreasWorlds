const units: [Intl.RelativeTimeFormatUnit, number][] = [
  ["year", 31536000],
  ["month", 2592000],
  ["week", 604800],
  ["day", 86400],
  ["hour", 3600],
  ["minute", 60],
];

const relative = new Intl.RelativeTimeFormat("en", { numeric: "auto" });

export function timeAgo(unixSeconds: number, now = Date.now() / 1000): string {
  if (!unixSeconds) {
    return "never";
  }
  const delta = Math.round(unixSeconds - now);
  for (const [unit, size] of units) {
    if (Math.abs(delta) >= size) {
      return relative.format(Math.round(delta / size), unit);
    }
  }
  return "just now";
}

export function splitAddress(address: string): { host: string; port: string } {
  const at = address.lastIndexOf(":");
  if (at <= 0) {
    return { host: address, port: "6767" };
  }
  return { host: address.slice(0, at), port: address.slice(at + 1) };
}

export function isValidNickname(name: string): boolean {
  return /^[A-Za-z0-9_[\]]{1,24}$/.test(name);
}

export function isValidPassword(password: string): boolean {
  return /^[!-~]{1,32}$/.test(password);
}

export function isValidAddress(address: string): boolean {
  const { host, port } = splitAddress(address.trim());
  const portNumber = Number(port);
  const hostOk = /^[A-Za-z0-9.-]{1,253}$/.test(host) && !host.startsWith(".") && !host.endsWith(".");
  return hostOk && Number.isInteger(portNumber) && portNumber > 0 && portNumber < 65536;
}

export function shortPath(path: string, max = 48): string {
  if (path.length <= max) {
    return path;
  }
  const tail = path.slice(-(max - 4));
  const cut = tail.indexOf("\\");
  return `${path.slice(0, 3)}…${cut > 0 ? tail.slice(cut) : tail}`;
}

export function pingTone(ping: number): "good" | "fair" | "poor" {
  if (ping < 80) {
    return "good";
  }
  return ping < 160 ? "fair" : "poor";
}
