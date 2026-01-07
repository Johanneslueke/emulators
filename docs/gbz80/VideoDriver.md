# VideoDriver Module

**File**: [src/gbz80/VideoDriver.hpp](../../src/gbz80/VideoDriver.hpp)

## Overview
The VideoDriver class provides output rendering for the Game Boy display. It supports multiple rendering backends including terminal output (with various character encodings) and UDP streaming for remote display. The driver operates independently of the PPU, consuming finished framebuffers.

## Render Modes

### 1. Blocks Mode
Uses Unicode block characters for 2×2 pixel grouping.
- **Characters**: Full block (█), upper/lower half blocks (▀▄), quarter blocks
- **Resolution**: 80×72 terminal cells (160×144 pixels)
- **Quality**: Good detail with moderate terminal size
- **Compatibility**: Requires Unicode support

### 2. Braille Mode
Uses Braille patterns for finer 2×4 pixel grouping.
- **Characters**: Braille dots (⠀⠁⠂⠃⠄⠅⠆⠇...) 
- **Resolution**: 80×36 terminal cells (160×144 pixels)
- **Quality**: Excellent detail, compact
- **Compatibility**: Requires Unicode + Braille-aware terminal

### 3. Ascii Mode
Uses ASCII characters based on pixel density.
- **Characters**: ` .:-=+*#%@` (increasing darkness)
- **Resolution**: 160×144 terminal cells (1:1 pixel mapping)
- **Quality**: Lower detail, larger output
- **Compatibility**: Universal (ASCII only)

### 4. Colored Mode
Uses ANSI color codes with space characters.
- **Characters**: Spaces with background colors
- **ANSI Colors**: 4 grayscale levels
- **Resolution**: 160×144 terminal cells
- **Quality**: Accurate colors, large output
- **Compatibility**: ANSI-capable terminals

### 5. Raw Mode
Direct 1:1 pixel mapping with background colors only.
- **Pixels**: Each pixel = one background-colored space
- **No Borders**: Full pixel control without decorative borders
- **Scaling**: Configurable via `GBEMU_SCALE` environment variable
  - Scale 1: 160×144 cells (full size)
  - Scale 2: 80×72 cells (half size)
  - Scale 3+: Further reductions
- **Quality**: Pixel-perfect when scale=1
- **Compatibility**: ANSI-capable terminals

### 6. UDP Mode
Streams raw framebuffer data over UDP.
- **Protocol**: Custom chunked format with frame IDs
- **Format**: Raw grayscale values (0-3) per pixel
- **Chunking**: Configurable chunk size (default 1400 bytes)
- **No Terminal Output**: Silent operation, network only
- **Use Case**: Remote viewing, external renderers

## Configuration

### Environment Variables

```bash
# Render mode selection
export GBEMU_VIDEO_DRIVER=raw      # blocks|braille|ascii|colored|raw|udp

# Raw mode scaling
export GBEMU_SCALE=2               # 1-4 (default: 1)

# UDP streaming
export GBEMU_UDP_HOST=192.168.1.100
export GBEMU_UDP_PORT=5000
export GBEMU_UDP_CHUNK_SIZE=60000  # Bytes per chunk (default: 1400)
```

### Selecting Mode
```cpp
VideoDriver driver;
// Mode selected automatically from GBEMU_VIDEO_DRIVER env var
```

## Key Methods

### Rendering
```cpp
std::string renderFrame(const GBPPU& ppu);
```
Renders current PPU framebuffer to string (for terminal modes) or sends via UDP.
- Returns ANSI-encoded string for terminal modes
- Returns empty string for UDP mode
- Non-blocking for all modes

### Screen Control
```cpp
static void clearScreen();
static void cursorHome();
```
Terminal manipulation helpers using ANSI escape codes.

### Raw Mode
```cpp
static void enableRawMode();
static void disableRawMode();
```
Enables/disables terminal raw mode for better rendering:
- Disables line buffering
- Disables echo
- Disables special key processing
- Required for flicker-free updates

### UDP Helpers
```cpp
bool isUdpEnabled() const;
int getUdpSocket() const;
```
Query UDP state (socket owned by VideoDriver).

## UDP Protocol

### Frame Format
```
Chunk Structure:
[4 bytes: frame_id (uint32_t, little-endian)]
[4 bytes: chunk_offset (uint32_t, little-endian)]
[4 bytes: chunk_size (uint32_t, little-endian)]
[4 bytes: total_size (uint32_t, little-endian)]
[N bytes: pixel data]
```

### Pixel Data
- 1 byte per pixel (values 0-3 for grayscale shades)
- Row-major order: top-left to bottom-right
- Total frame size: 160 × 144 = 23,040 bytes

### Chunking
Large frames are split into multiple UDP packets:
- Each chunk includes frame ID for reassembly
- Chunk offset indicates position in full frame
- Client reconstructs full frame from chunks

### Example Client (Python)
```python
import socket

sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
sock.bind(('0.0.0.0', 5000))

frames = {}
while True:
    data, addr = sock.recvfrom(65535)
    frame_id = int.from_bytes(data[0:4], 'little')
    offset = int.from_bytes(data[4:8], 'little')
    chunk_size = int.from_bytes(data[8:12], 'little')
    total_size = int.from_bytes(data[12:16], 'little')
    pixels = data[16:]
    
    # Reassemble frame
    if frame_id not in frames:
        frames[frame_id] = bytearray(total_size)
    frames[frame_id][offset:offset+chunk_size] = pixels
    
    # Check if complete
    if len(frames[frame_id]) == total_size:
        render_frame(frames[frame_id], 160, 144)
        del frames[frame_id]
```

## Terminal Integration

### Frame Update Patterns

**Flicker-free (with raw mode)**:
```cpp
VideoDriver::enableRawMode();
VideoDriver::clearScreen();

while (running) {
    // Run emulator...
    
    if (ppu.isFrameReady()) {
        VideoDriver::cursorHome();  // Move to top-left
        std::string output = driver.renderFrame(ppu);
        std::cout << output << std::flush;
    }
}

VideoDriver::disableRawMode();
```

**Simple (with flicker)**:
```cpp
while (running) {
    if (ppu.isFrameReady()) {
        VideoDriver::clearScreen();
        std::cout << driver.renderFrame(ppu);
    }
}
```

### Performance Optimization
- **Dirty Checking**: Caches previous frame, only updates if changed
- **Buffering**: Pre-builds full output string before printing
- **Cursor Control**: Uses `cursorHome()` instead of `clearScreen()` to avoid flicker

## Implementation Details

### ANSI Escape Sequences
```cpp
// Cursor control
"\033[H"           // Home (top-left)
"\033[2J"          // Clear screen

// Colors (background)
"\033[48;5;232m"   // Black (shade 3)
"\033[48;5;240m"   // Dark gray (shade 2)
"\033[48;5;248m"   // Light gray (shade 1)
"\033[48;5;255m"   // White (shade 0)

// Reset
"\033[0m"          // Reset all attributes
```

### UDP Socket Management
```cpp
private:
    int udp_fd_;              // Socket file descriptor
    sockaddr_in udp_addr_;    // Target address
    bool udp_enabled_;        // UDP mode active
    bool udp_bound_;          // Socket created/bound
    uint32_t udp_frame_id_;   // Sequential frame ID
    size_t udp_chunk_size_;   // Bytes per UDP packet
```

Socket is created once and reused:
- Non-blocking mode
- Errors logged but don't stop emulation
- Automatic reconnection not implemented (stateless UDP)

### Frame Caching
```cpp
private:
    std::array<uint8_t, 160 * 144> previous_frame_;
    bool is_dirty_;
    bool screen_initialized_;
```
Caching avoids redundant rendering when frame hasn't changed (rare in games).

## Usage Examples

### Basic Terminal Output
```cpp
#include "VideoDriver.hpp"
#include "GBPPU.hpp"

GBZ80::VideoDriver driver;
GBZ80::GBPPU ppu;

VideoDriver::enableRawMode();
VideoDriver::clearScreen();

// Game loop
while (running) {
    vm.run(70224);  // One frame
    
    VideoDriver::cursorHome();
    std::cout << driver.renderFrame(ppu) << std::flush;
}

VideoDriver::disableRawMode();
```

### UDP Streaming
```bash
# Start emulator with UDP output
GBEMU_VIDEO_DRIVER=udp \
GBEMU_UDP_HOST=192.168.1.100 \
GBEMU_UDP_PORT=5000 \
GBEMU_UDP_CHUNK_SIZE=60000 \
./gbemu game.gb
```

### Multiple Output Modes
```cpp
// Can instantiate multiple drivers (not recommended)
VideoDriver terminal_driver;  // Will use default mode
VideoDriver udp_driver;       // Separate instance for network

// Better: use environment variables and single instance
```

## Integration with InputDriver

VideoDriver owns the UDP socket and shares it with InputDriver:
```cpp
VideoDriver video;
InputDriver input;

if (video.isUdpEnabled()) {
    input.setNetworkSocket(video.getUdpSocket());
}
```

This allows bidirectional communication over same connection:
- **Outbound**: Video frames (VideoDriver → UDP)
- **Inbound**: Input commands (UDP → InputDriver)

## Troubleshooting

### Terminal Issues
- **Garbled Output**: Terminal may not support Unicode/Braille
  - Solution: Use `ascii` or `colored` mode
- **Flickering**: Raw mode not enabled
  - Solution: Call `enableRawMode()` before rendering
- **Slow Rendering**: Terminal too slow for full frames
  - Solution: Use `raw` mode with scale > 1

### UDP Issues
- **No Output**: Check firewall, network connectivity
- **Dropped Frames**: Chunk size too large for network MTU
  - Solution: Reduce `GBEMU_UDP_CHUNK_SIZE`
- **Out of Order**: UDP doesn't guarantee ordering
  - Solution: Client must reassemble using frame_id and offset

## Future Enhancements
- OpenGL/SDL backend for native windowing
- Frame rate limiting in driver
- Configurable color palettes (green tint, custom themes)
- Capture to file (screenshot, video recording)

## References
- [ANSI Escape Codes](https://en.wikipedia.org/wiki/ANSI_escape_code)
- [Unicode Block Elements](https://en.wikipedia.org/wiki/Block_Elements)
- [Braille Patterns](https://en.wikipedia.org/wiki/Braille_Patterns)
