# InputDriver Module

**File**: [src/gbz80/InputDriver.hpp](../../src/gbz80/InputDriver.hpp)

## Overview
The InputDriver class handles input from multiple sources (keyboard and UDP network) and translates them into Game Boy joypad state. It provides non-blocking input polling, raw terminal mode for direct key capture, and network input reception for remote control.

## Input Sources

### 1. Keyboard Input
Direct keyboard capture using terminal raw mode:
- **Keys Mapped**:
  - Arrow keys: D-Pad (Up, Down, Left, Right)
  - Z: A button
  - X: B button
  - Enter: Start
  - Backspace/Shift: Select
  - Q: Quit (application-level)

### 2. UDP Network Input
Receives input commands over UDP socket:
- **Protocol**: Text-based single-character commands
- **Socket**: Shared with VideoDriver (bidirectional communication)
- **Connection**: Connects on first packet using `connect()`, then uses `recv()`
- **Format**: One command byte per packet
  - `u`: Up
  - `d`: Down
  - `l`: Left
  - `r`: Right
  - `a`: A button
  - `b`: B button
  - `s`: Start
  - `e`: Select (Enter)
  - `R`: Release all (reset all buttons)

## Key Features

### 1. Raw Terminal Mode
```cpp
void enableRawMode();
void disableRawMode();
```
Enables direct key capture:
- Disables line buffering (characters available immediately)
- Disables echo (keys don't print to screen)
- Disables canonical mode (no Enter required)
- Disables signal processing (Ctrl+C handled manually)

**Terminal Settings Modified**:
```cpp
termios.c_lflag &= ~(ICANON | ECHO | ISIG);  // Disable canonical, echo, signals
termios.c_cc[VMIN] = 0;                      // Non-blocking read
termios.c_cc[VTIME] = 0;                     // No timeout
```

### 2. Non-blocking Polling
```cpp
void pollInput(GBJoypad& joypad);
```
Polls all input sources without blocking:
- Reads available keyboard input
- Checks for network packets
- Updates joypad state
- Returns immediately if no input

### 3. Network Socket Sharing
```cpp
void setNetworkSocket(int fd);
int getNetworkSocket() const;
```
Attaches to UDP socket owned by VideoDriver:
- Allows bidirectional UDP communication
- First packet triggers `connect()` to sender
- Subsequent reads use `recv()` instead of `recvfrom()`
- Optimizes for single-client scenarios

## Input Flow

```mermaid
sequenceDiagram
    participant App as Main Loop
    participant Input as InputDriver
    participant Joypad as GBJoypad
    participant Keyboard as stdin
    participant UDP as UDP Socket
    
    loop Each Frame
        App->>Input: pollInput(joypad)
        
        par Keyboard Check
            Input->>Keyboard: isInputAvailable()
            alt Input available
                Keyboard-->>Input: character
                Input->>Input: handleKey(char)
                Input->>Joypad: pressButton() / releaseButton()
            end
        and UDP Check
            Input->>UDP: recv() [non-blocking]
            alt Packet available
                UDP-->>Input: command byte
                Input->>Input: handleNetworkPacket()
                Input->>Joypad: pressButton() / releaseButton()
            end
        end
        
        Input-->>App: return (joypad updated)
    end
```

## Key Methods

### Lifecycle
```cpp
InputDriver();
~InputDriver();
```
Constructor/destructor handle resource cleanup (restore terminal settings).

### Raw Mode Control
```cpp
void enableRawMode();
void disableRawMode();
```
Enable before starting input polling, disable on exit.

### Input Polling
```cpp
void pollInput(GBJoypad& joypad);
```
Main entry point called each frame or frequently in main loop.

### Input Availability
```cpp
bool isInputAvailable() const;
```
Checks if keyboard input available without consuming it (uses `select()`).

### Network Setup
```cpp
void setNetworkSocket(int fd);
```
Must be called after VideoDriver creates UDP socket:
```cpp
VideoDriver video;
InputDriver input;
if (video.isUdpEnabled()) {
    input.setNetworkSocket(video.getUdpSocket());
}
```

## Key Mapping

### Keyboard Layout
```
Game Boy        Keyboard
─────────────────────────
D-Pad Up        ↑
D-Pad Down      ↓
D-Pad Left      ←
D-Pad Right     →
A Button        Z
B Button        X
Start           Enter
Select          Backspace / Shift
```

### Network Commands
```
Command    Game Boy Button
─────────────────────────
'u'        D-Pad Up
'd'        D-Pad Down
'l'        D-Pad Left
'r'        D-Pad Right
'a'        A Button
'b'        B Button
's'        Start
'e'        Select
'R'        Release All
```

## Implementation Details

### State Tracking
```cpp
private:
    struct termios original_termios_;  // Saved terminal state
    bool raw_mode_enabled_;            // Raw mode active
    uint8_t pressed_keys_;             // Bitmap of currently pressed keys
    int net_fd_;                       // Network socket (not owned)
    bool net_connected_;               // Socket connected to peer
```

### Connection Optimization
On first UDP packet received:
```cpp
// Extract sender address
struct sockaddr_in sender_addr;
socklen_t addr_len = sizeof(sender_addr);
ssize_t n = recvfrom(net_fd_, buffer, sizeof(buffer), 0,
                     (struct sockaddr*)&sender_addr, &addr_len);

// Connect socket to sender
connect(net_fd_, (struct sockaddr*)&sender_addr, addr_len);
net_connected_ = true;

// Future reads use recv() (faster)
```

Benefits:
- Avoids `recvfrom()` overhead on every packet
- Filters packets from other sources
- Slightly faster packet reception

### Logging
Detailed logging for debugging network input:
```cpp
std::cerr << "[InputDriver] UDP input from " << client_ip 
          << ":" << client_port 
          << " (" << bytes << " bytes): " << command << "\n";
```
Enable by checking stderr output.

### Error Handling
- **Keyboard errors**: Logged but not fatal
- **Network errors**: Logged, continue operation
- **Terminal restoration**: Guaranteed in destructor via RAII

## Integration Example

### Basic Setup
```cpp
#include "InputDriver.hpp"
#include "VideoDriver.hpp"
#include "GBJoypad.hpp"

GBZ80::InputDriver input;
GBZ80::VideoDriver video;
GBZ80::GBJoypad joypad;

// Enable raw mode for keyboard
input.enableRawMode();

// Setup network input if UDP enabled
if (video.isUdpEnabled()) {
    input.setNetworkSocket(video.getUdpSocket());
}

// Main loop
while (running) {
    input.pollInput(joypad);
    vm.run(1000);
}

// Cleanup
input.disableRawMode();
```

### With Signal Handling
```cpp
#include <signal.h>

volatile sig_atomic_t should_exit = 0;

void signal_handler(int sig) {
    should_exit = 1;
}

int main() {
    signal(SIGINT, signal_handler);
    signal(SIGTERM, signal_handler);
    
    InputDriver input;
    input.enableRawMode();
    
    while (!should_exit) {
        input.pollInput(joypad);
        // ...
    }
    
    input.disableRawMode();  // Critical cleanup
    return 0;
}
```

### Network-Only Mode
```cpp
// Disable keyboard, use network only
InputDriver input;
// Don't call enableRawMode()

input.setNetworkSocket(video.getUdpSocket());

while (running) {
    input.pollInput(joypad);  // Only checks network
    // ...
}
```

## UDP Input Client Example

### Python Client
```python
import socket
import sys

sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
target = ('192.168.1.100', 5000)

# Send commands
sock.sendto(b'a', target)  # Press A
time.sleep(0.1)
sock.sendto(b'R', target)  # Release all
```

### Interactive Client
```python
import socket
import select

sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
target = ('192.168.1.100', 5000)

mapping = {
    'w': b'u', 's': b'd', 'a': b'l', 'd': b'r',
    'z': b'a', 'x': b'b', '\n': b's', ' ': b'e'
}

print("WASD=move, Z=A, X=B, Enter=Start, Space=Select")
while True:
    key = sys.stdin.read(1)
    if key in mapping:
        sock.sendto(mapping[key], target)
        print(f"Sent: {mapping[key]}")
```

## Terminal Compatibility

### Tested Terminals
- ✓ xterm
- ✓ gnome-terminal
- ✓ konsole
- ✓ iTerm2
- ✓ Windows Terminal (WSL)
- ✓ alacritty
- ⚠ tmux/screen (some issues with raw mode)

### Known Issues
- **tmux**: May require `tmux set -g escape-time 0`
- **SSH**: Latency may affect input responsiveness
- **Ctrl+C**: Captured in raw mode, need custom handling

## Troubleshooting

### Keyboard Not Working
- **Raw mode not enabled**: Call `enableRawMode()` before polling
- **Terminal incompatibility**: Try different terminal emulator
- **Permissions**: Some terminals require specific permissions

### Network Input Not Working
- **Socket not set**: Call `setNetworkSocket()` after VideoDriver initialization
- **Firewall blocking**: Check firewall rules
- **Wrong format**: Commands must be single bytes matching protocol

### Input Lag
- **Polling frequency**: Call `pollInput()` more frequently
- **Network latency**: Use local network, avoid WiFi
- **Terminal performance**: Reduce video output complexity

## Performance Considerations

### Polling Frequency
```cpp
// High frequency (every instruction)
while (running) {
    input.pollInput(joypad);
    vm.step();
}

// Lower frequency (every frame)
while (running) {
    input.pollInput(joypad);
    vm.run(70224);  // Full frame
}
```
Higher frequency = more responsive, more CPU usage.

### Network Optimization
- `connect()` after first packet reduces per-packet overhead
- Non-blocking sockets prevent stalling on network delays
- Small packet size (1 byte) minimizes latency

## Future Enhancements
- Configurable key mappings
- Gamepad/joystick support (via SDL or similar)
- Input recording/replay
- Macro support
- Multiple simultaneous network clients

## References
- [termios man page](https://man7.org/linux/man-pages/man3/termios.3.html)
- [UDP Socket Programming](https://www.geeksforgeeks.org/udp-server-client-implementation-c/)
