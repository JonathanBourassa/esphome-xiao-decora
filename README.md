# XIAO Decora

An experimental Home Assistant and Music Assistant remote for the Seeed XIAO ESP32-S3 Plus with the 1.47-inch touch display. English and French, with native LVGL animation.

**Already installed?** [Connect your existing panel to updates](#update-an-installed-panel). Keep your paired key and device name.

## First install

1. In ESPHome Device Builder 2026.12.2 or later, create a device named `xiao-decora`. For additional panels, give each a unique name.
2. Copy the [starter YAML](decora.yaml) into the device editor. Set `name` to the device name you just chose and `friendly_name` to the label you want in Home Assistant. Builder uses the standard `wifi_ssid` and `wifi_password` secrets.
3. Save, validate, then install via USB. Builder downloads the [firmware package](firmware.yaml) from GitHub and compiles it with your settings. No extra files to copy. After pairing, use wireless installs.

The [legacy USB image](https://raw.githubusercontent.com/JonathanBourassa/esphome-xiao-decora/main/xiao-decora-0.2.0.factory.bin) is still **0.2.0**. For that image, use [ESPHome Web](https://web.esphome.io/), join Decora-Setup via the QR code and enter Wi-Fi details. If the portal stays closed, open [192.168.4.1](http://192.168.4.1/) while connected. Press USR2 once to reopen its QR. Pair and upgrade it before using the current touchscreen features.

**Using an isolated IoT network?** See [album artwork on an isolated IoT VLAN](#album-artwork-on-an-isolated-iot-vlan) if the song details appear without a cover.

## Pair

On a trusted network, add the discovered ESPHome device in Home Assistant under **Settings → Devices & services** within 15 minutes of power-up. Restart an unpaired panel to reopen setup.

For a factory install, then choose **Take control** in Device Builder to import the [factory configuration](factory.yaml). Keep the discovered device name for the first update. Accept the pairing request in Builder if prompted and confirm the API key is saved before updating wirelessly.

## Screen saver

The backlight turns off after five minutes without a touch or button press. While music plays through Music Assistant or the linked speaker, the display stays on. Pausing or stopping playback starts a fresh countdown. The panel stays connected while the screen is dark.

Touch anywhere to wake the screen. Tap again to use a control. Either physical button wakes the display and still works normally. Starting playback also wakes the screen.

On the XIAO device page in Home Assistant, set **Configuration → Screen timeout** to 1–120 minutes or enter **0** to disable automatic shutoff. The panel remembers this setting after a restart.

## Tap to talk

Swipe left from Assist for Music or right for History. Start along either edge or on the status text for extra room. A swipe across the pulse also works. Dragging away from a tap cancels the microphone request.

Tap the blue pulse or **TAP HERE** to start the XIAO microphone. When it turns green and shows **Listening**, speak toward the XIAO. The ring and bars respond to the sound it picks up. A steady small green circle means the mic is listening in a quiet room. Tap the circle again during startup or listening to cancel.

The ring turns amber during **Processing**. **Reply sent** means the panel requested an announcement on **Satellite speaker**. If you hear nothing, check that the XIAO’s Home Assistant voice pipeline has speech-to-text and text-to-speech configured, that the panel can perform Home Assistant actions, and that the linked speaker can reach the HA audio URL. The panel has no local speaker.

The pulse always uses the XIAO microphone, including after a longer press. To speak through the linked assistant’s own microphone, say its wake word near that device. The XIAO listens only when you activate it.

Tap the centered microphone to toggle the switch you chose in setup. A red circle and slash appear when Home Assistant confirms that listening is disabled. With **Enable Voice Assistant** on a Louder, this disables wake-word activation only. You can still tap the pulse to start Assist. With a dedicated **Mic mute** switch, the same icon indicates microphone mute. A dim icon means no switch state is available.

### Which assistant answers?

The top of the main screen shows **Assistant** from the XIAO device page. Tap-to-speak uses this primary choice. **Assistant 2** and the linked satellite's wake word do not change the heading. Home Assistant's **Area** still filters setup suggestions. The name refreshes about once a minute and when you start a request.

With **Preferred** and a single assistant, the panel uses that name. With several assistants, Home Assistant lists the choices alphabetically and keeps the preferred choice separately. Choose a name directly for the simplest setup, or keep **Preferred** and use one of these options.

- **Follow changes automatically.** Add [preferred-assistant.yaml](preferred-assistant.yaml) once to Home Assistant's `configuration.yaml`. If you already have `command_line:`, append just the sensor list item under that key. Check the configuration and restart Home Assistant. Confirm `sensor.decora_preferred_assistant` shows the starred name in Developer Tools. Allow up to two minutes for changes to reach the panel. This optional sensor reads only the local Assist pipeline file under `/config/.storage` and publishes just the preferred name. The internal file format may change with Home Assistant releases. Never edit that file.
- **Use a fixed fallback.** Add `decora_preferred_name: "Home Assistant"` under the panel's existing `substitutions:` in ESPHome, using the exact name of your preferred assistant. Update it if your preference changes. A live sensor takes precedence. The label alone never changes which assistant answers.

When the name cannot be determined, the panel shows **Assist**.

## Voice history

Swipe right from Assist to read the latest request and reply. Scroll vertically for longer replies and earlier turns. Swipe left to return to Assist.

**You** or **Vous** shows what Home Assistant recognized through this XIAO. The next line identifies the assistant that supplied the spoken reply. New local requests use the same assistant name as the main screen.

On the XIAO device page in Home Assistant, choose **Configuration → History style → Transcript** or **Chat bubbles**. Both use the same text. In **Chat bubbles**, the blue bubble points up to **You** or **Vous** on the right. The green bubble points up to the assistant’s name on the left. The setting persists across restarts.

The XIAO holds six exchanges in RAM until restart. Anyone at the panel can read them. The text comes from the current Assist run’s recognized speech and text-to-speech input. For a standard Home Assistant pipeline these correspond to the debug run’s recognized text and plain spoken reply. A custom pipeline can change the spoken text. ESPHome limits each field to 500 bytes. The built-in display font uses plain Latin equivalents for common French accents. If the XIAO receives a question without speech text, the panel shows **No spoken reply**.

### Optional history from a linked ESPHome satellite

The linked satellite normally shares only its status. To include its future conversations, add the [satellite history package](satellite-history.yaml) to that satellite. This forwards completed questions and replies through Home Assistant. It does not send microphone audio to the panel, trigger either microphone or import earlier debug runs. The text travels as Home Assistant action data and may appear in logs or traces. Only enable this on a trusted satellite and a panel where it is appropriate to display these conversations.

1. Update the XIAO first. Check that **Voice satellite** points to the correct satellite and confirm the XIAO action name ending in `_record_turn` under **Developer tools → Actions**.
2. Save the package as `packages/satellite-history.yaml` beside the satellite configuration, in the packages subdirectory. Set `decora_history_action` to the action from step 1 and `decora_history_name` to the assistant label to display.
3. Under the satellite’s existing `packages:` section, after its voice package, add the line below. If the satellite uses custom voice callbacks, check that the original actions and the history actions both appear in the validated configuration.

    ```yaml
      decora_history: !include packages/satellite-history.yaml
    ```

4. Validate and install the satellite firmware. In **Settings → Devices & services → ESPHome**, use the gear beside the satellite entry and enable **Allow the device to perform Home Assistant actions** if you trust it with that permission.
5. Say the satellite’s wake word, ask a question and wait for the spoken answer. Swipe right on the XIAO. The satellite sends one pair when speech synthesis starts. A request without a spoken reply is skipped. To stop sharing, remove the package from the satellite configuration and reinstall it.

The XIAO checks the source against its linked voice satellite. A mismatch, an offline panel or a disabled action permission can prevent delivery. Missed turns are not queued.

## Music screen

Swipe left from Assist to open Music and right to return. Playback also opens Music automatically. A voice interaction temporarily takes priority.

Music shows the cover above the artist and song title. The XIAO keeps the current cover in RAM. While it loads, or if no usable cover is available, a vinyl record spins during playback and stops in place on pause. The label turns under two reflections that shift slightly once per revolution.

The record label shows which player the panel controls. You’ll see the Music Assistant logo for the linked Music Assistant player and the Home Assistant logo for direct speaker playback. The panel follows player states. If both report playback, Music Assistant takes priority because the speaker may be mirroring it.

ESPHome Builder downloads both Lottie files through [vinyl.yaml](vinyl.yaml) at build time. The animations are embedded in the firmware and work without internet access.

The XIAO downloads artwork in the background, keeping up to 512 KiB of compressed image data in PSRAM. It decodes JPEGs a few rows at a time. A new cover cancels the previous request. The panel tries the direct player picture (`entity_picture`) first, then the Home Assistant proxy (`entity_picture_local` or a relative proxy path) via configured HTTPS and finally local HTTP on port 8123. It remembers the last working route until reboot. If all routes fail, it waits ten seconds and retries once.

To add a trusted Home Assistant HTTPS address for the proxy, add `decora_art_https: "https://ha.example.org"` under the existing `substitutions` in your device header. Replace the example with your own Home Assistant origin, without a path or trailing slash. Keep that header on future updates. Never paste a signed artwork link into the configuration.

### Optional music visualizers

In Home Assistant, open the **XIAO device → Configuration → Music visualizer**. The selection survives a restart. **Disabled** is the default. It leaves the normal album view in place and disconnects both visualizer sources. Neither source uses the XIAO microphone.

Choose **Sendspin** or **MilkDrop** to enable two music views. Swipe **up or down** once to switch between **Album artwork** and **Animation**. You can swipe edge to edge or hold in the middle and then slide. Swipe right from either view to return to Assist.

Three more choices on the XIAO device page are saved across restarts. You can set them before connecting a source.

| Setting | Default | What it changes |
| --- | --- | --- |
| Default music view | Album artwork | Choose Album artwork or Animation when Music opens. A swipe changes the current view until you leave Music. |
| Animation style | Neon Rings | Pick one of 15 styles, including Spectrum EQ. |
| Visualizer layout | Classic | Classic keeps the artwork-sized visual, labels and controls. Overlay puts translucent controls over the full display. Immersive fills the screen and hides the controls. |

**In Immersive, tap once to reveal controls for five seconds.** A track change briefly shows the artist and title. The physical volume buttons work in every layout. Swipe up or down to return to the cover and keep the controls visible.

**Previously using Spectrum EQ as your default?** After updating, Music opens on Album artwork. Set **Animation style** to **Spectrum EQ** and **Default music view** to **Animation** to open directly on the equalizer. Existing animation choices keep their saved positions.

When the source is disabled, Music opens on the cover with full controls. With a source selected, the cover stays available until live data arrives and returns if data drops out. An amber page dot marks a pending view. Swipe to a visualizer manually to see connection messages. Pausing freezes a live view.

#### Animation styles

The designs are drawn locally in RGB565. Thirteen take inspiration from [Vizz](https://vizz.fm/) presets and adapt their shapes and density to this screen. The traces interpret frequency levels and beats. They do not represent raw waveform samples. No Vizz account, browser or additional downloads are needed.

| Log ID | Animation style | Vizz reference | Portrait effect |
| --- | --- | --- | --- |
| 0 | Neon Rings | Original | Three glowing loops follow bass, mids and treble. |
| 1 | Golden Ripples | Equalizer Rings 9 | Tilted gold rings dissolve into dots on navy. |
| 2 | Wireframe Tunnel | Audio Tunnel 8 | Violet and pink polygon rings twist into the distance. |
| 3 | Twin Waves | Nostalgia 1 | Two vertical traces, rotated 90°, with color cycling and inward trails. |
| 4 | Prism Falls | Nostalgia 4 | White peaks rise from below in a shifting cone of light. |
| 5 | Drift | Nostalgia 7 | A single color-cycling trace, rotated 90°, leaves rippling echoes. |
| 6 | Wave Tiles | Wavy Form 3 | Pairs of bright waves repeat down the screen. |
| 7 | Silk Ribbon | Wavy Form 4 | Bass drives a glowing woven ribbon. Beats open the folds and treble adds fine ripples. |
| 8 | Kaleidoscope | Wavy Form 5 | Dots form a radial, six-fold pattern against deep red. |
| 9 | Cascade | Wavy Form 7 | Stacked waves ripple through a colored cascade. |
| 10 | Ember | Wavy Form 12 | Warm gold and copper contours drift across a dark background. |
| 11 | Light Fall | Light Fall 2 | Highlights run down continuous strands that fan outward. Bass colors the center, mids and treble color the sides, and sudden rises briefly warm the outer strands. |
| 12 | Particle Dance | Particle Dance 2 | Bright particles drift independently and bloom on bass peaks. |
| 13 | Dot Grid | Dot Grid 4 | A glowing red lattice twists and ripples, rotated 90°. |
| 14 | Spectrum EQ | Original | Twelve frequency bands with peak markers. The display leaves the sound unchanged. |

#### Testing on a panel

Play the same track with each layout. Try swiping from the top edge to the bottom and back without holding first. Also try holding in the middle for one second before sliding up or down, then test pause, resume and a track change. In Immersive, a single swipe from the animation should show the cover or vinyl with controls. Wait six seconds and check that the cover stays visible. Swipe again to restore the animation. A tap should reveal the controls without issuing a playback command.

After ten seconds of uninterrupted rendering, ESPHome logs a `decora.viz` line with the style ID (14 for Spectrum EQ), canvas dimensions, frames generated per second, average and maximum drawing time in microseconds, and longest interval between generated frames in milliseconds. Display transfer and touch latency are separate from drawing time. A 172 × 320 canvas uses one reusable 107.5 KiB PSRAM buffer.

#### Sendspin

1. Enable Sendspin on the player that will produce sound. In Music Assistant, verify the speaker actually uses the Sendspin output. A speaker listed only as **Home Assistant MediaPlayers → Native** needs a compatible output before it can lead a Sendspin group.
2. Select **Sendspin** on the XIAO. In Music Assistant, pair the XIAO display if prompted. For a manual pairing code, open Music on the panel and swipe up. The panel requires pairing and does not accept unpaired control.
3. Group the XIAO display with the playing Sendspin speaker in Music Assistant. Keep the XIAO's **Music Assistant player** and **Satellite speaker** links pointed at the players you want to control. Check those links if your speaker changes entity IDs. The panel follows the group you assign, so choose the same room for both.

The XIAO requests synchronized frequency levels, beats, title, artist and album art. It produces no sound. The cover view uses Sendspin metadata and a mint **SEND SPIN** record when a Sendspin track has no cover. Without Sendspin track information the existing player metadata and artwork remain available. Playback status and transport controls still follow the Home Assistant links. If the bars stay idle, check the group and whether the server supports the visualizer role. On isolated networks, verify Sendspin discovery and connectivity between Music Assistant and both devices.

#### MilkDrop

Use this option for audio decoded by Music Assistant, including a speaker using the Home Assistant native output. Playback sent straight to a speaker outside Music Assistant may have no waveform.

1. In **Music Assistant → Settings → Marketplace**, find and add **MilkDrop Visualizer**. This beta plugin's viewer protocol can change. The panel targets the Music Assistant 2.11.2 waveform format.
2. Set up a trusted secure WebSocket endpoint for the Music Assistant server. It must support WebSocket upgrades at `/milkdrop_visualizer`. Use the server's own secure origin or a trusted HTTPS reverse proxy with a valid certificate. A Home Assistant sidebar or ingress URL will not work. From an isolated IoT VLAN, allow the panel to reach that host and port.
3. Create a Music Assistant access token for a dedicated user with access to the player. Keep the token private. Raw ESPHome validation output may contain the token even when it looks hidden. Do not share that output or your compiled firmware. Save it in **ESPHome Device Builder → Secrets** as `decora_ma_token`. Add the following top-level block above the update marker in this panel's YAML. Replace the example host. Keep this block in your personal header across updates.

```yaml
decora_visuals:
  server: "wss://music.example.org"
  token: !secret decora_ma_token
```

4. Install wirelessly, then select **MilkDrop**. For the native Home Assistant output, leave **MilkDrop player ID** empty to use the linked satellite speaker entity ID. For other outputs enter the exact player ID from Music Assistant. With MilkDrop selected, the panel connects when the player starts buffering or playing. It keeps receiving data across screen changes, so network traffic continues on Assist and History during playback. Pausing, stopping or choosing **Disabled** closes the connection. The XIAO runs the MilkDrop connection and frequency analysis on the other CPU core. It samples fewer waveforms while the cover is visible and resumes full analysis on the selected animation. Timing depends on the position reported by the player.

If you swipe before the first frame is ready, the amber dot marks the requested view. The cover or vinyl stays visible until the view opens automatically. Swipe back to the cover to cancel the request. After 12 seconds without a frame, **Waiting for data** appears. Connection and configuration errors appear immediately.

If the first view takes a while, check **ESPHome Builder → Logs** for `decora.visuals`. Each time is measured from the start of that connection attempt. Compare the connection, authentication, first waveform, clock synchronization and first displayable frame times. A waveform can arrive before the clock is ready. The panel waits for both so it can match the animation to playback.

**Quick hardware check** — Start a familiar track, swipe through all three views, pause and resume, then skip tracks. Confirm that artwork and text follow the song, that the bars respond to the music, and that swiping over a transport button leaves playback alone. Switch back to **Disabled** and verify that only the cover view remains.

## Album artwork on an isolated IoT VLAN

If your cover appears, skip this step. If the artist and title appear but the vinyl keeps spinning on an album with a cover, check which device starts each connection. This applies to both USB and Builder installs of firmware with album artwork.

Home Assistant connects **to the XIAO** for controls and metadata over the [ESPHome API](https://www.home-assistant.io/integrations/esphome/) (normally TCP 6053). **The XIAO starts a separate connection** to fetch each cover. A firewall that only allows replies from the IoT network can pass the song title and still block the picture.

1. Play an album with artwork. In Home Assistant, open **Developer tools → States** and find the playing Music Assistant `media_player` entity. Look at `entity_picture`. For a link like `http://music.example.org:8095/imageproxy/…`, the destination is the server behind `music.example.org` on TCP 8095. Use your actual host and port. Keep the full URL private.
2. Pick **one** route below. Start with the direct image server if you want the panel to reach only Music Assistant. If the link starts with `/api/media_player_proxy/`, use the Home Assistant route. The panel can also use the proxy when `entity_picture_local` is available.

   | Route | Destination | TCP destination port |
   | --- | --- | --- |
   | Music Assistant directly | Image server from `entity_picture` | Port in the URL, for example 8095 |
   | Local Home Assistant proxy | Home Assistant server | 8123 over HTTP on a trusted local network |
   | Configured HTTPS proxy | Your trusted Home Assistant HTTPS endpoint | 443 unless you configured another port |

3. Keep VLAN isolation enabled. Allow the **XIAO alone** to initiate TCP connections to that host and port, with source port **Any** and return traffic allowed. Place the exception above the matching block. Use a device selector or reserve the panel’s IP. For a hostname, make sure the panel can resolve it. No inbound internet port forwarding is needed.
4. Play a **different album** to trigger a fresh request. In **ESPHome Builder → Logs**, look for `decora.art` and `Cover ready via player`, `HA local` or `HA HTTPS`. An earlier failed route is harmless if the next one succeeds. If every attempt times out, check the firewall for that source, destination and port. A working cover on your computer tests only the computer’s connection.

**UniFi example.** In **Network → Settings → Zones**, select the IoT source row and Internal destination column, then **Create Policy**. Choose **Device** for the panel, **Allow**, **IP** for the image server, **Specific** for its destination port and **TCP**. Enable **Auto Allow Return Traffic** if replies aren’t already allowed. Check the order in the [zone matrix](https://help.ui.com/hc/en-us/articles/115003173168-Zone-Based-Firewalls-in-UniFi). [Insights → Flows](https://help.ui.com/hc/en-us/articles/32201256219799-Traffic-Flows-and-Traffic-Logging-in-UniFi-Network) can show blocked requests when logging is available. An empty log alone doesn’t prove a connection succeeded.

## Physical buttons

| Button | Press once | Hold | Double-click |
|---|---|---|---|
| USR1 (−) | Lower volume one step | Keep lowering | Restart the XIAO immediately |
| USR2 (+) | Raise volume one step | Keep raising | Open or close the Wi-Fi QR screen |

Each tap or repeat changes the volume by 2 percentage points, with limits of 0% and 100%. The panel waits for the player to report its volume before sending a change.

The percentage follows the current view. Assist controls the satellite speaker and Music controls the active player. Hold for continuous adjustment. Release to stop. A single press waits 280 ms for a possible second click. Holding starts after 450 ms and repeats every 250 ms. Changing views stops the repeat.

A restart keeps Wi-Fi, pairing and saved links. The QR code is for the Decora-Setup hotspot. When the screen says **DECORA-SETUP / OFF**, the hotspot is inactive. Opening the screen leaves the current Wi-Fi connection alone.

## Update an installed panel

### Already using the package

If the bottom of your device YAML contains `files: [firmware.yaml]`, setup is complete. To install an update, open the panel in ESPHome Device Builder, **Validate**, then **Install → Wirelessly**. Check the firmware version in Home Assistant under **Device info** after restart.

Builder checks the [GitHub package](https://esphome.io/components/packages/#remote-packages) on validation and install. The panel stays on its installed version until you install again. Check [Decora changes](https://github.com/JonathanBourassa/esphome-xiao-decora/commits/main/) for releases. The Builder update badge alone can miss changes to Decora. Only Builder needs access to GitHub. If a fetch fails, check the log before installing because Builder may reuse a cached copy.

### One-time migration from a long YAML

Back up the device YAML. If it has a `# === DECORA UPDATE START ===` line, select from the beginning of that line to the very end. Replace the selection with the [short package block](update.txt). Keep everything above the marker. Save, validate and install wirelessly. Your name, Wi-Fi, pairing and OTA settings stay local. Move any custom edits from below the marker before replacing it.

### Other migration options

**Whole file for a stock, paired panel** — Back up your YAML. In Builder, open **Native API → Encryption → Use secret** and save the current paired key under Builder’s suggested name. If the key is missing, recover it from the Home Assistant device’s **Device info → ⋮ → Show encryption key**. Keep the existing key.

Download [update.html](update.html) and open it locally. Enter the existing device name and friendly name, then choose where Wi-Fi is saved. Check the displayed secret name against Builder (`xiao-decora` uses `xiao_decora__encryption_key`). If it matches, choose **Copy full YAML**, replace the entire file, save, validate and install wirelessly. The page only needs names, never the key. This replaces customizations.

**Custom settings on 0.2.0 or an early 0.3.0 file without the marker** — Back up the YAML first. Verify that `api → encryption → key` holds the existing paired key or a working secret reference. If missing, recover the existing key from Home Assistant first. Keep the key private.

1. Delete from `  min_version:` through `  manage_ota: true`, including both lines. Keep the Wi-Fi, OTA and API blocks.
2. Under `api:`, select from the first line **after** `  reboot_timeout: 0s` through the end. It should start with `  actions:` or `  homeassistant_states:`. If your key is below that line, move it with its encryption block above the timeout before selecting.
3. Paste [update.txt](update.txt) there, starting the marker at column one. Verify the name and key remain above it, then save, validate and install. Future releases only need validation and a wireless install.

## Link devices

**0.12.4** guides you on the XIAO touchscreen. You need a Home Assistant voice satellite and a speaker. Music Assistant and microphone mute are optional. No script, blueprint or extra integration is required for setup.

1. In Home Assistant, assign the XIAO to the same **Area** as your voice satellite. If you used the old Decora blueprint, disable its automation.
2. Under **Settings → Devices & services → ESPHome**, select the gear beside the XIAO entry. Enable **Allow the device to perform Home Assistant actions** and submit. Only grant this access to a panel you trust. [About this permission](https://www.home-assistant.io/integrations/esphome/#options)
3. Look at the touchscreen. Setup opens automatically on an unconfigured panel. Tap **Retry** if you just enabled access. The panel suggests devices in your room. Choose by name when there are several, or tap **All rooms** to look elsewhere.
4. Review the suggested devices. Tap a row to change it or choose **None** for an optional control. Tap **Save** to apply changes and restart the XIAO. **Cancel** leaves your settings alone.

On the XIAO device page, **Voice satellite** identifies the assistant whose activity the panel follows. **Voice listening control** is the single optional switch behind the mic icon. The panel keeps your existing link during an update.

Choose the switch under **Mic / wake word** on the touchscreen, or enter the switch entity ID in **Voice listening control** and press **Apply device links**. Clear the field and apply to disconnect it. If **Device links** says **Check voice listening control**, the panel kept the previous switch. Check the ID and availability or choose a switch on the touchscreen.

Choose **Enable Voice Assistant** on a Louder to turn wake-word listening on or off. Turning off wake-word listening leaves manual Assist available. Choose **Mic mute** only for a switch that mutes the microphone when on. If neither is available, choose **None**.

Tap the gear in the top-right corner to return to setup. On Music, you can swipe up or down starting anywhere in the header, including the gear. Changing the satellite prompts a new search for the other controls. Moving the XIAO to a different Home Assistant area keeps your saved choices.

On the Home Assistant device page, **Configuration → Language** switches between French and English. **Diagnostic → Device links** shows the connection status. For manual setup, enter entity IDs under **Configuration** and press **Apply device links**. Commands pause while edits are pending.

The published [0.2.0 factory image](https://raw.githubusercontent.com/JonathanBourassa/esphome-xiao-decora/main/xiao-decora-0.2.0.factory.bin) uses the [legacy room blueprint](blueprints/decora.yaml). For the touchscreen wizard, use the 0.12.4 Builder configuration on a new panel or [update an installed panel](#update-an-installed-panel).

[Decora files (MIT)](LICENSE) · [Third-party notices](THIRD_PARTY_NOTICES.md) · [Firmware source and licenses (includes GPLv3 ESPHome runtime)](xiao-decora-0.2.0-source.zip)

Factory SHA-256 `8393ada46f07ea88cc7e48fc235dfe32843ee43300e99c57f8f5fa5396c1ea82`
