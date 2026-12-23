import assert from "node:assert/strict";
import { readFileSync } from "node:fs";
import test from "node:test";
import { CONFIG_ADDRESS, CONFIG_SIZE, encodeSettings, parseSettings, SettingsError } from "../settings.js";

const form = {
  ssid: "Дача 2", password: "correct horse", backend_host: "192.168.1.50",
  backend_port: "9101", ntp_server: "pool.ntp.org",
  static_ip: "", netmask: "", gateway: "", dns_server: "",
  poll_interval_s: "3", stale_after_s: "30",
};

test("valid form values become KEY=VALUE settings", () => {
  const settings = parseSettings(form);
  assert.equal(settings.backend_host, "192.168.1.50");
  assert.equal(settings.backend_port, 9101);
  assert.equal(settings.poll_interval_s, 3);
  assert.equal(settings.static_ip, "");
});

test("static IP requires all four fields", () => {
  const withIp = parseSettings({ ...form, static_ip: "192.168.1.40", netmask: "255.255.255.0", gateway: "192.168.1.1", dns_server: "192.168.1.1" });
  assert.equal(withIp.static_ip, "192.168.1.40");
  assert.equal(withIp.netmask, "255.255.255.0");
});

test("encoding is null-terminated KEY=VALUE text, padded to one sector", () => {
  const block = encodeSettings(parseSettings(form));
  assert.equal(block.length, CONFIG_SIZE);
  const end = block.indexOf(0);
  assert.ok(end > 0 && end < CONFIG_SIZE);
  const text = new TextDecoder().decode(block.slice(0, end));
  for (const key of ["wifi_ssid", "wifi_pass", "backend_host", "backend_port",
    "ntp_server", "poll_interval_s", "stale_after_s"]) {
    assert.ok(new RegExp(`^${key}=`, "m").test(text), `missing ${key}`);
  }
});

test("address matches the config partition in partitions.csv", () => {
  const table = readFileSync(new URL("../../partitions.csv", import.meta.url), "utf8");
  const row = table.split("\n").find((line) => line.trim().startsWith("config,")).split(",");
  assert.equal(Number(row[3].trim()), CONFIG_ADDRESS);
});

test("invalid values name their field", () => {
  const cases = [
    ["ssid", ""], ["ssid", "я".repeat(17)], ["password", "short"], ["password", "x".repeat(64)],
    ["backend_host", ""], ["backend_host", "http://x"], ["backend_port", "0"], ["backend_port", "70000"],
    ["static_ip", "999.1.1.1"], ["poll_interval_s", "1"], ["stale_after_s", "9"],
  ];
  for (const [field, value] of cases) {
    assert.throws(
      () => parseSettings({ ...form, [field]: value }),
      (error) => error instanceof SettingsError && error.field === field,
      `${field}=${value}`,
    );
  }
  assert.equal(parseSettings({ ...form, password: "" }).wifi_pass, "");
});
