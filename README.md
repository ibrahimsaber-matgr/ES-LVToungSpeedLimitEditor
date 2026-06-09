# OTA_LVtoung — STM32 FreeMASTER Vehicle Speed Controller

Firmware for the **STM32F103C8T** (Blue Pill) that sits between a laptop and a vehicle controller, implementing the **NXP FreeMASTER** binary protocol to read and inject vehicle speed over UART.

This is the embedded-side companion to the [ControllerBus_SnifferLVToung](https://github.com/ibrahimsaber-matgr/ControllerBus_SnifferLVToung) reverse-engineering project.

---

## Hardware

| Component | Details |
|---|---|
| MCU | STM32F103C8T6 (Blue Pill), 72 MHz (HSE 8 MHz × PLL×9) |
| Vehicle UART | USART1 — PA9 (TX), PA10 (RX) — **38 400 baud 8N1** |
| SIM800L GSM | USART2 — PA2 (TX), PA3 (RX) — **115 200 baud 8N1** |
| Debug / Aux | USART3 — PB10 (TX), PB11 (RX) — **115 200 baud 8N1** |
| DMA | USART1 RX → DMA1 Ch5 (circular), USART2 RX → DMA1 Ch6 (circular) |

USART1 connects to the vehicle controller's **TTL UART connector** (not the RS485 port).  
PC13 drives the SIM800L reset line (active-low).

---

## Software Architecture

```
main.c
  └── FreeMASTER console (semihosting stdin/stdout)
        ├── LISTEN   — raw byte monitor (3 s window)
        ├── PING     — FreeMASTER heartbeat (0x2B 0xC0)
        ├── READ     — read current speed from param 0x0AC2
        ├── LOOPBACK — TX→RX echo test on USART1
        ├── SIMRST   — reset SIM800L and capture boot output
        ├── AT:<cmd> — probe AT command at 9600/115200/57600/38400 baud
        └── <hex>    — send raw hex frame and print ACK

fremaster.c / fremaster.h
  ├── FM_Heartbeat()      — session keepalive
  ├── FM_ReadSpeed()      — read speed (km/h) from vehicle ECU
  ├── FM_SetSpeed(kmh)    — write speed to vehicle ECU
  ├── FM_BuildSpeedFrame() — encode float km/h → 11-byte FreeMASTER write frame
  └── FM_Checksum()       — 2's-complement checksum over payload bytes
```

---

## FreeMASTER Protocol

The vehicle controller firmware identifies as **NXP FreeMASTER**. All frames share the same structure:

```
[0x2B] [CMD] [payload...] [CHECKSUM]
```

Checksum = `(0x100 - sum(bytes[1..n-1])) & 0xFF`

| Operation | Frame (hex) | Notes |
|---|---|---|
| Heartbeat | `2B C0 40` | ACK starts with `2B` |
| Read speed | `2B 04 05 02 C2 0A 00 00 29` | Param addr `0x0AC2` |
| Write speed | `2B 05 07 02 C2 0A 00 00 <lo> <hi> <cs>` | Value = km/h × 10, little-endian |

Speed response: `2B 00 <lo> <hi>` → value = `(hi<<8 | lo) / 10.0` km/h

---

## Building

Open in **STM32CubeIDE** and build with the default *Debug* configuration.  
The linker script `STM32F103C8TX_FLASH.ld` targets the 64 KB flash variant.

> Semihosting (`initialise_monitor_handles()`) must be enabled in the debug configuration for `printf`/`stdin` to work over the SWD probe.

---

## Console Usage

Connect a SWD debugger and open the semihosting console (or a serial terminal on USART3 if re-routed). The firmware prints a `>` prompt.

```
> PING
Heartbeat: OK

> READ
Speed: 28.0 km/h

> AT:AT
BRR @ 9600 = 0x1D4C
AT RX @9600: OK

> 2B C0 40
TX: 2B C0 40
RX: 2B 00
```

---

## Related

- [ControllerBus_SnifferLVToung](https://github.com/ibrahimsaber-matgr/ControllerBus_SnifferLVToung) — Python sniffer, analyzer, and frame sender used to reverse-engineer this protocol
