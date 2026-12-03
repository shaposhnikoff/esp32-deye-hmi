# Single-screen Overview

```mermaid
flowchart TD
    Boot["Boot"] --> Create["Construct Overview and System"]
    Create --> Backlight["Keep backlight on despite a saved timeout"]
    Backlight --> Refresh["Refresh telemetry and schedule every 500 ms"]
    Refresh --> Show["Render 24-hour dial and live status"]
    Show -->|long press on legend| Pin{"PIN set and locked?"}
    Pin -->|yes| Ask["Ask for PIN"]
    Ask -->|correct| System["System page"]
    Ask -->|wrong or cancel| Show
    Pin -->|no| System
    System -->|Back or 2 min idle| Show
    System -->|Install confirmed| Version{"Same project and newer version?"}
    Version -->|no| System
    Version -->|yes| Update["Download, verify, restart"]
    Capture["HTTP screenshot request"] --> Select{"Screen is Overview?"}
    Select -->|yes| Refresh
    Select -->|no| Reject["Reject unavailable page"]
```
