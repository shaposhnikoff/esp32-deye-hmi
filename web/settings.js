// The KEY=VALUE text the firmware reads from the "config" partition.
// Limits match components/app/settings.c (settings_from_text).

export const CONFIG_ADDRESS = 0x820000;
export const CONFIG_SIZE = 4096;

export class SettingsError extends Error {
  constructor(field, message) {
    super(message);
    this.field = field;
  }
}

const bytes = (text) => new TextEncoder().encode(text);

function integer(values, field, minimum, maximum) {
  const text = String(values[field]).trim();
  const value = Number(text);
  if (!/^\d+$/.test(text) || value < minimum || value > maximum) {
    throw new SettingsError(field, `Введите целое число от ${minimum} до ${maximum}`);
  }
  return value;
}

function password(value) {
  const n = value.length;
  if (n === 0 || (n >= 8 && n <= 63)) return value;
  if (n === 64 && /^[0-9a-fA-F]{64}$/.test(value)) return value;
  throw new SettingsError(
    "password",
    "От 8 до 63 символов (или 64 шестнадцатеричных). Для открытой сети оставьте пустым",
  );
}

function host(value) {
  const text = value.trim();
  if (!text || /[/:@?#[\] \t\r\n]/.test(text)) {
    throw new SettingsError("backend_host", "Введите адрес сервера без http:// и пути");
  }
  return text;
}

function ipv4(value, field) {
  const text = value.trim();
  const parts = text.split(".");
  const valid = parts.length === 4 &&
    parts.every((p) => /^\d{1,3}$/.test(p) && Number(p) <= 255) && text.length <= 15;
  if (!valid) throw new SettingsError(field, "Введите IPv4-адрес, например 192.168.1.10");
  return text;
}

/** Validates the form values and returns the object written to the board. */
export function parseSettings(values) {
  const ssid = String(values.ssid);
  const ssidLength = bytes(ssid).length;
  if (ssidLength < 1 || ssidLength > 32 || ssid.includes("\0")) {
    throw new SettingsError("ssid", "Введите имя сети, не длиннее 32 байт (16 русских букв)");
  }
  const staticIp = String(values.static_ip).trim();
  const ipFields = staticIp
    ? { static_ip: ipv4(staticIp, "static_ip"),
        netmask: ipv4(values.netmask, "netmask"),
        gateway: ipv4(values.gateway, "gateway"),
        dns_server: ipv4(values.dns_server, "dns_server") }
    : { static_ip: "", netmask: "", gateway: "", dns_server: "" };

  return {
    wifi_ssid: ssid,
    wifi_pass: password(String(values.password)),
    backend_host: host(values.backend_host),
    backend_port: integer(values, "backend_port", 1, 65535),
    ntp_server: String(values.ntp_server).trim() || "pool.ntp.org",
    ...ipFields,
    poll_interval_s: integer(values, "poll_interval_s", 2, 60),
    stale_after_s: integer(values, "stale_after_s", 10, 3600),
  };
}

/** Encodes KEY=VALUE lines, null-terminated and padded to one flash sector. */
export function encodeSettings(settings) {
  const lines = [
    `wifi_ssid=${settings.wifi_ssid}`,
    `wifi_pass=${settings.wifi_pass}`,
    `backend_host=${settings.backend_host}`,
    `backend_port=${settings.backend_port}`,
    `ntp_server=${settings.ntp_server}`,
    `static_ip=${settings.static_ip}`,
    `netmask=${settings.netmask}`,
    `gateway=${settings.gateway}`,
    `dns_server=${settings.dns_server}`,
    `poll_interval_s=${settings.poll_interval_s}`,
    `stale_after_s=${settings.stale_after_s}`,
  ].join("\n") + "\n";
  const text = bytes(lines);
  const block = new Uint8Array(CONFIG_SIZE).fill(0xff);
  if (text.length >= CONFIG_SIZE) throw new Error("Settings do not fit");
  block.set(text);
  block[text.length] = 0;
  return block;
}
