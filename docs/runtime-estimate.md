# Battery time estimate

The Overview uses the configured combined battery capacity of **20,000 Wh**
(four approximately 5 kWh batteries) and a **20% cutoff**. The capacity is the
build option `CONFIG_DEYE_BATTERY_CAPACITY_WH` (`idf.py menuconfig` ->
*Deye HMI*); it is not stored on the device, so a rebuild applies a new value
and older firmware's saved `bat_wh` key is ignored. The cutoff is kept in
display settings (`bat_cut`). The Prometheus exporter supplies SOC
and signed battery power but does not publish pack capacity or shutdown SOC.
Its `deye_tou_slot_capacity_percent` is a Time of Use target for each slot,
not the battery's physical capacity or global cutoff.

The 7B Overview estimate is
`(SOC - 20) / 100 * 20000 Wh / max(5-minute average house load W, 50 W)`.
It uses recent one-minute history buckets when available, and the current
measured load on startup. It is unavailable when telemetry or load is missing,
or the inverter reports a fault. At or below the cutoff, runtime is zero.
The schedule coverage chip requires runtime to exceed the outage duration by
15 minutes; it is hidden while schedule data is unavailable.

The asterisk on `RUNTIME*` marks an estimate.
Battery capacity is approximate; effective capacity changes with temperature,
age and BMS limits. Future power use or charge rate may differ from the
current sample. No inverter or Modbus settings are changed by this feature.
