# Presentation and display flows

## 7. Xorg DRI3 and native presentation

```mermaid
sequenceDiagram
 participant G as Gallium
 participant K as DRM / typed copy
 participant B as Shared BO / DMA-BUF
 participant X as Xorg DDX / DRI3
 participant P as Present / scanout
 G->>K: Submit render
 K-->>G: Qualified retirement
 G->>K: Native copy if required
 K->>B: Retired shared surface
 G->>X: Export / import associated resource
 X->>P: Present serial
 P-->>X: Complete / Idle
 X-->>G: Consumer lifetime evidence
```

A DMA-BUF export, an imported pixmap, a completed native job and visible pixels are distinct observations. The exact Mini 12 DDX used X.Org 1.21.1.16, video ABI 25.2 and a private linear DRI3 path; stock Xorg compatibility is not established.

## 8. Browser failure isolation

```mermaid
flowchart TD
 A["Open public app in isolated profile"] --> B{"DNS / TLS and resources available?"}
 B -->|No| N["Network / service issue"]
 B -->|Yes| C{"WebKit creates context and window?"}
 C -->|No| W["Consumer / loader issue"]
 C -->|Yes| D{"Native geometry accepted?"}
 D -->|No| S["Inspect first shader or state refusal"]
 D -->|Yes| E{"Native retire + expected pixels?"}
 E -->|No| G["GPU or publication investigation"]
 E -->|Yes| F{"Visible responsive UI?"}
 F -->|No| P["Compositor / consumer investigation"]
 F -->|Yes| Q["Qualified workload on this build"]
```

R140 local WebGL passed 496 expected pixels and seven native submissions. Its final WhatsApp attempt resolved DNS but exited before creating a window, with no new GPU submissions; the application is not qualified. Discord and Telegram are separate workloads.

## 9. 2D admission and performance decision

```mermaid
flowchart LR
 A["Fill or copy"] --> B["Check dimensions, format and ownership"]
 B --> C{"Native route qualified?"}
 C -->|Yes| D["Typed engine operation"]
 C -->|No| E["Explicit refusal / independent CPU 2D path"]
 D --> F["Retire, check visible pixels"]
 E --> G["Document actual execution path"]
```

An independently measured CPU fill optimization may be appropriate for Xorg 2D, but it must never be counted as SGX 3D. Native Wayland and general compositor qualification remain pending.