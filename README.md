# bluetoothForHardwareTeam

## PlatformIO instructions

PlatformIO is a VS code addon currently it has an alien/bug icon and has verified ownership of platformio.org. The creator is also platformio.

### Initialization instructions

1) Install the PlatformIO extension in VS code (if it is not already on the machine).
2) Open the project at the root level (where the .ini file is).
3) Find the alien/bug icon on the side bar of VS code.
4) Click on the alien/bug icon.
5) Might need to wait a minute for the platformIO library to initialize and build elements that are in the git ignore. *might say there is no .ini file but give it 10 minutes tops before trying to relocate it.*
6) Ensure the seed_xiao_esp32_s3 section is there.
7) Celebrate project is initialized and can be built for the device.

### Loading it onto the device

1) Follow the Initialization instructions if you haven't already done so
2) Navigate to the seed_xiao_esp32_s3 section
3) If it is not already enlarged, enlarge it and the general section.
4) Connect the IBDC device to the computer through a usb connection.
5) Click 'Upload' or 'Upload and Monitor' under the seed_xiao_esp32_s3 > General panel in the PlatformIO Project Tasks.
6) Wait for confirmation of finished upload.
7) Upon confirmation the VS code terminal is no longer needed unless it is being used for monitoring.

### Developer Notes

There are build flags in sdkconfig.defaults that relate to the BLE interface. These can not be removed without causing the stack size to be reduced to 100 bytes or less for NimBLE resulting in a lot of crashes. With that said if someone was to edit platformio.ini, sdkconfig.defaults, sdkconfig.seed_xiao_esp32_s3, or a CMakeLists.txt then before the next upload they will need to do a full clean and build cycle. It is recommended that at this time they also comment out the line mentioned under the QOL update.

Note on **AUSTIN_COMPILES** Macro in IDBC.ino, beyond testing this macro should stay in 1 or be removed. The whole point of the macro is to allow a development board the use of a button to debug features in real time.

#### QOL update for PlatformIO

Comment out // managed_components > espressif_esp32-camera >driver >cam_hal.c line 299

#### Constraints

BLE messages can only send 512 as a MAX limit. Our goal has been to optimize to use that full size but it does get split up behind the scenes. Therefore, ImageChunker.h's `IMAGE_CHUNK_DATA_SIZE` is a capped value based on the rest of the proto message size. This is also configured in sdkconfig.defaults. Initially Arduino was able to handle it behind the scenes but now we actually have control over it. Secondarily, conceptually we can just blast the app with protobuf messages, but remember that the app can only process and listen to a buffer so fast before the device should fill it in. Therefore, we need to keep a delay in between chunks so the app can actually receive it. The final constraint that is also arguably the most important is our own processing power. When doing heavy processing tasks like sd card operations it is important to load a yield so the WDT can reset. Otherwise we will timeout and be forced into a reboot. Post reboot we will still capture and store images but we won't transmit anything which is less than ideal.

#### PlatformIO vs Arduino Oddities

The language change made it important to add logging in other ways than the direct `serial.println()`. Therefore, we started using ESP's log mechanism which has been redirected to the IDBC.ino's `serial_print()` function. Later on it is possible and seemingly easy to update the logs to point to a different function if IDBC.ino is replaced. There is a file called idf_component.yml and that was an attempt to solve the camera not being accepted and causing stack trace errors. Since it was added there have been fewer errors but if information comes to light that it is not serving that purpose then it can be deleted. The test folder itself is a PlatformIO designed test folder to work with github actions and therefore would not work with Arduino. This means that the folder would need to be removed to ensure Arduino doesn't complain about double declarations. That being said since it is not called with device code and github needs arduino/esp libraries then we had to supplement them inside the test folder which is what the mocks are. Also note how the test profile is built, you need to include the file in the build otherwise it won't be used as the compiler will optimize it out.

Whatever else the case may be,

```Arduino
bool bleInUse(void) { return true; }
bool btInUse(void) { return true; } 
```

can not be removed or the system itself will stop working properly. Also as mentioned above, the sdkconfig files are editable but without them our ability to transmit messages gets quickly reduced to negligable attempts.

#### Libraries necessary for development and loading

NimBLE is the library that is handling the bluetooth connection for the IDBC program.

NanoPB has a repository that will allow developers to convert a .proto file into a pb.c and a pb.h for NimBLE to process.

There are a lot of libraries associated esp_idf system and the alternative is arduino libraries or less effective memory optimizations that'll possibly cause a crash.

## Sequence Diagrams

Steps marked *(planned)* are the intended design and are not yet implemented.

### 1. Detecting and notifying (during a ride)

```mermaid
sequenceDiagram
autonumber
participant Main as Main Loop
participant ST as StorageTask
participant IM as IncidentManager
participant BLE as BLEHandler
participant App as Phone App

Note over IM,BLE: At boot, saved incidents on the SD card are scanned into a pending list
Main->>Main: Detector confirms an incident
Main->>ST: CMD_INCIDENT_CONFIRMED
ST->>ST: Save images and data.csv to RecordedDataN/incidentM
ST->>IM: Add to pending list (planned)
ST->>BLE: Send notification (planned: automatic)
alt Phone connected and subscribed
    BLE->>App: EventNotification
else Phone not connected
    Note over BLE,App: Nothing is sent. The incident waits on the SD card.
end
```

### 2. Reviewing incidents (user opens the app later)

```mermaid
sequenceDiagram
autonumber
participant App as Phone App
participant BLE as BLEHandler
participant IM as IncidentManager

Note over App,BLE: Commands arrive on the RX characteristic, are queued, and are handled every 15 ms
opt Phone missed notifications (planned)
    App->>BLE: PendingEventListRequest
    BLE->>IM: Get unacknowledged event IDs
    IM-->>BLE: Event IDs
    BLE->>App: PendingEventList
end
opt App wants details for an incident
    App->>BLE: EventInfoRequest (event_id)
    BLE->>IM: Read distance and image timestamp
    IM-->>BLE: distance_cm and timestamp
    BLE->>App: EventNotification
end
```

### 3. Transferring images and cleanup

```mermaid
sequenceDiagram
autonumber
participant App as Phone App
participant BLE as BLEHandler
participant IM as IncidentManager
participant IC as ImageChunker

App->>BLE: ImageTransferRequest (event_id, start_from_image, start_from_chunk)
BLE->>IM: Find incident folder
IM-->>BLE: Folder path
loop For each image in the incident
    BLE->>App: ImageInfo (size and total_chunks)
    loop For each chunk, 50 ms apart
        BLE->>BLE: Read chunk bytes from SD
        BLE->>IC: Build ImageChunk
        IC-->>BLE: ImageChunk
        BLE->>App: ImageChunk
    end
end
App->>BLE: EventTransferAck (event_id)
BLE->>IM: Remove incident from list and wipe folder
IM-->>BLE: Done
```

## Extra Pathing Information

Our Program is called in IDBC.ino by init_ble(). This takes the setup function into the BLEHandler.cpp. From there NVS storage is accessed for previous devices, semaphores and queues are created and then nimBLE services are engaged and the task is set to run in the background.

Once that is complete, control returns to the IDBC loop() as per arduino patterned devices. In said loop BLEHandler.cpp is handed control every so often to handle tasks in the queue. {handle_pending_bluetooth_tasks()} which access the queues, gets information out of the stored proto and sends it to the handle_protobuf_command or attempt to deal with images for sending.

### handle_protobuf_command

#### App to device

##### Image Transfer Request

This one will pass control to IncidentManager.c to find the target event's path and then store that information in a struct along with image numbers and time. This will then update the queue with the actual request.

##### Event Transfer Acknowledgment

This case will get the target path from IncidentManager like the image transfer request. Then it will access IncidentManager again to remove_incident_node which snags the mutex, adjusts the lists connection points, and then returns to BLEHandler.cpp. This allows for the longer recursive directory removal which will access the stored path of the top folder for that incident and remove any directories and any files associated with it. Finally returning back to BLEHandler.cpp.

##### Event Info Request

This will snag the semaphore, search the pending Incidents list, and if found then store the information. If needed it will go get_incident_event_metadata which accesses the folder on the SD card and reads the csv file. Before releasing the semaphore and sending the information through notify_phone_of_event which just wraps it in the correct Protobuf message. If it can't be found then a warning is logged and the case is broken out of.

##### Settings

As of right now a log is mentioned but since this requires further implementation nothing actually happens.

##### Default

As of right now just an error log is output. Since we can't act on information we don't have.

### Image sends

This pulls an item off of the bleImageRequestQueue, opens the target folder checks we can access it and then creates the buffers. If we can't access it we close and leave. Otherwise we start an active stream (so we can send one chunk after another) send an image info payload through send_device_to_app_response and then send chunks. Sending chunks requires us to calculate the total chunks in ImageChunker, and keep track of which chunk we're on. For active streams we have a delay built in as to not overwhelm the app. Otherwise it will check the chunk buffer and slide it down as needed to send chunks successfully across proto without ble limits and without stack canaries being triggered. All image chunking and tolerances occurs in ImageChunker.c and the macros I believe are all stores in ImageChunker.h.

### Bluetooth Events

On connection we stay in BLE Handler, we update connected device list and store that back in nvs. This process follows gap_event_handler and that logs it, updates a boolean flag check, and attempts to optimize connection for packet sending. There is a case for disconnection as well where we restart advertising and update the flags as needed. Also lots of other cases that we don't really need to go over as they are to bypass Bluetooth safety configs on both android and IOS that would prevent stable long-term connection. On a protobuf message: rx_characteristic_access_cb(...) checks the packer and adds it to the cmd queue so we can deal with it on main stack and not hit stack canaries.

## Known Issues and Backlog

### Known Issues

| # | Issue | Behavior / Impact | Status |
|---|-------|-------------------|--------|
| 1 | Camera frame-buffer overflow | `cam_hal: FB-OVF` is logged, and the first `esp_camera_fb_get` capture times out, even right after a successful camera init. PSRAM is enabled (reports 8388608 bytes). | Open. Untried: lower XCLK, higher `jpeg_quality` number, `fb_count = 1`. |
| 2 | Capture failures are handled quietly, not fixed | A failed capture triggers a 30 s cooldown and rate-limited "queue full" logging so the storage task is not blocked or flooded. | Mitigation only; see #1 for the root cause. |
| 3 | No automatic resume after a mid-transfer disconnect | On disconnect or unsubscribe, the device aborts the active stream (verified on hardware). The image is sent again only when a new Transfer Image request arrives; the incident stays on the SD card until then. | By design for now. |
| 4 | Repeated trigger during a transfer | A second button press mid-stream sends another event notification while an image is still transferring. | Longer debounce added on one dev branch only; not a general fix. |
| 5 | Recorded-data folder with no image | Some recorded data folders contain no image. | Open (T#160). |
| 6 | Protobuf version mismatch | Generated `.pb.c/.h` files in firmware are v0.3.2. `IBDC_v0.3.3.proto/.options` exist. | Moving to v0.3.3 is pending approval. |
| 7 | File naming mismatch | `IDBC.ino` vs. `IBDC_v0.3.x.pb.*` | Rename once a new name is chosen. |

### Backlog / Deferred

- **Time sync (proposed):** a device/app time sync was proposed and marked "nice to have." For now, incident timestamps use the device's own millisecond counter. Clock request/response stubs are commented-out cases and are not reachable. The settings message catch is implemented.
- **Automatic incident detection without a button:** the intended end state. The current test flow uses a button, or a wire touched to the button pin on boards without one (`AUSTIN_COMPILES`).
- **Performance measurements:** baseline (T#169) and image transfer times (T#191) are not yet recorded. One image was observed taking about 16 s in a single test.
- **Buffer and stack tuning:** reduce BLE stack size and enlarge the image buffer (T#163, T#164).
- **Test programs:** incident manager, image chunker, and BLE handler (T#158, T#159, T#218).

## Image Chunker Demo

The Image Chunker demo demonstrates how an image is:

1. Read from a file as raw bytes.
2. Identified as JPEG or PNG.
3. Divided into 400-byte `ImageChunk` payloads.
4. Reassembled into the original byte sequence.
5. Verified to be byte-for-byte identical to the original image.

### Requirements

The demo is currently built and tested using GCC through MSYS2 UCRT64.

### Building

From the repository root, open an MSYS2 UCRT64 terminal and run:

```bash
gcc -Isrc/main/IDBC -Isrc/main/IDBC/Nanopb -c src/main/IDBC/ImageChunker.c -o ImageChunker.o
gcc -Isrc/main/IDBC -Isrc/main/IDBC/Nanopb -c src/main/IDBC/IBDC_v0.3.2.pb.c -o IBDC_v0.3.2.pb.o
gcc -Isrc/main/IDBC -Isrc/main/IDBC/Nanopb -c src/main/IDBC/Nanopb/pb_common.c -o pb_common.o
gcc -Isrc/main/IDBC -Isrc/main/IDBC/Nanopb -c src/main/IDBC/Nanopb/pb_encode.c -o pb_encode.o
gcc -Isrc/main/IDBC -Isrc/main/IDBC/Nanopb -c src/main/IDBC/Nanopb/pb_decode.c -o pb_decode.o
gcc -Isrc/main/IDBC -Isrc/main/IDBC/Nanopb -c src/main/IDBC/ImageChunkerDemo.c -o ImageChunkerDemo.o
gcc -Isrc/main/IDBC -Isrc/main/IDBC/Nanopb ImageChunkerDemo.o ImageChunker.o IBDC_v0.3.2.pb.o pb_common.o pb_encode.o pb_decode.o -o ImageChunkerDemo.exe
```

### Running

```bash
./ImageChunkerDemo.exe <input-image> <output-image>
```

----------------------------------------------------------------------------------------------------------------------------
