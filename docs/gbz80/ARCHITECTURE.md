# Game Boy VM Architecture

The VM composes CPU, memory bus, PPU, input, and output drivers into a frame-oriented loop. This page captures the high-level structure and timing flow for quick onboarding.

## Core pieces
- VM orchestrates boot, the main loop, and wiring between devices; see [src/gbz80/VM.hpp](src/gbz80/VM.hpp).
- CPU (Machine) implements LR35902 execution, interrupts, and timer bookkeeping; see [src/gbz80/Machine.hpp](src/gbz80/Machine.hpp).
- Memory owns the bus, cartridge banking, boot ROM gate, DMA, and IO callbacks; see [src/gbz80/Memory.hpp](src/gbz80/Memory.hpp).
- PPU handles LCD timing, modes, and framebuffer generation; see [src/gbz80/GBPPU.hpp](src/gbz80/GBPPU.hpp).
- VideoDriver outputs frames to a terminal surface or UDP sink; see [src/VideoDriver.hpp](src/VideoDriver.hpp).
- InputDriver translates keyboard or UDP text events into joypad state; see [src/InputDriver.hpp](src/InputDriver.hpp).
- Joypad exposes the hardware latch on the bus; see [src/Joypad.hpp](src/Joypad.hpp).
- Serial and APU stubs are wired but lightweight compared to CPU/PPU.

## Component wiring
```mermaid
flowchart TB
  subgraph Core
    VM["VM (main loop + orchestration)"]
    CPU["Machine / CPU (LR35902 + interrupts + timer)"]
    MEM["Memory (bus, MBC, IO)"]
    PPU["GBPPU (LCD modes, framebuffer)"]
    APU["APU (sound stub)"]
    JOY["Joypad (input latch)"]
    SERIAL["Serial (link port)"]
  end
  subgraph Frontends
    VID["VideoDriver (terminal/UDP)"]
    IN["InputDriver (keyboard/UDP)"]
  end
  subgraph Media
    BOOT["Boot ROM gate"]
    CART["Cartridge ROM/RAM (MBC)"]
  end
  subgraph IO
    UDPIN["UDP input feed"]
    KEY["Keyboard"]
    UDPVID["UDP video sink"]
    TERM["Terminal renderer"]
  end

  VM --> CPU
  CPU <--> MEM
  CPU --> PPU
  CPU --> APU
  CPU --> SERIAL
  CPU <--> JOY
  MEM <--> BOOT
  MEM <--> CART
  PPU --> MEM
  PPU --> VID
  JOY <-- IN
  VID --> UDPVID
  VID --> TERM
  IN --> UDPIN
  IN --> KEY
```

## Frame and interrupt flow
```mermaid
sequenceDiagram
    participant VM as VM
    participant CPU as Machine/CPU
    participant MEM as Memory
    participant PPU as GBPPU
    participant VID as VideoDriver
    participant IN as InputDriver
    participant JOY as Joypad

    loop main loop
        IN->>JOY: poll keyboard/udp
        VM->>CPU: step cycles until events
        CPU->>MEM: read/write bus (including IO)
        CPU->>PPU: tick PPU for consumed cycles
        PPU->>MEM: fetch VRAM/OAM
        PPU-->>VM: raise STAT/VBlank when frame ready
        VM->>VID: blit framebuffer lines/frames
        VID-->>VM: non-blocking send (terminal/udp)
    end
```

## Notes
- Memory dispatches IO callbacks so peripherals observe bus writes instantly.
- PPU signals STAT/VBlank; VM uses those interrupts to schedule rendering into the driver.
- InputDriver keeps UDP sockets open after the first packet to avoid reconnect overhead.
- VideoDriver targets either terminal output or an external UDP consumer without blocking the main loop.
