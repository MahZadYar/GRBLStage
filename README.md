# GRBLStage Device Adapter Documentation

The **GRBLStage** is a Micro-Manager device adapter that allows you to control any GRBL-based CNC machine or XY stage directly from the Micro-Manager software. It translates Micro-Manager XY stage commands (like Move, Home, Stop) into the standard G-Code instructions that a GRBL firmware board (such as an Arduino running GRBL) understands over a serial connection.

## What it does
- **XY Translation:** Interprets coordinate movements from Micro-Manager and converts them into standard absolute or relative G-code `G0` (rapid positioning) movement instructions payloaded to the GRBL hardware controller.
- **Unit Conversion:** Micro-Manager normally deals in steps and micrometers (μm) depending on its configuration, while GRBL typically operates in millimeters (mm). This adapter bridges the math, using a configurable Step Size (in μm/step) to map Micro-Manager's coordinates seamlessly.
- **Hardware Integration:**
  - Homing (`$H`)
  - Stop/Feed Hold (`!`)
  - Zeroing/origin coordinates (`G92 X0 Y0`)
  - Automatically unlocking alarms on initialization (`$X`).

## Prerequisites
1. Micro-Manager (preferably nightly build or version matching the compilation environment)
2. A hardware logic board flashed with GRBL firmware (v0.9 or v1.1 recommended).
3. A Windows PC with Microsoft Visual Studio (for compiling the C++ device adapter).

## Installation & Configuration

### 1. Connecting the Device
1. Connect your GRBL board (e.g., Arduino Uno/Nano) via USB to your computer.
2. Note the **COM Port** number assigned to it in the Windows Device Manager (e.g., `COM3`).

### 2. Loading into Micro-Manager
1. Ensure the compiled `mmgr_dal_GRBLStage.dll` file is placed inside your main Micro-Manager installation directory (where all other `mmgr_dal_*.dll` files live).
2. Open Micro-Manager and go to **Devices > Hardware Configuration Wizard**.
3. Choose **Create new configuration** (or modify an existing one).
4. On the **Available Devices** step, expand the GRBL folder/device. Select the `GRBL_XY_Stage` device and click **Add**.
5. When prompted with configuration properties, you must select the appropriate COM Port (`port_`) assigned to your GRBL device. 
   *(Note: You might need to add a generic `Serial Manager` device pointing to your Arduino's COM port first, set to a baud rate of 115200, which is GRBL's standard baud rate).*
6. Set the `StepSizeUm` mapping based on your machine's steps/mm calibration. For example, if your machine is set to 200 steps/mm, 1 step is 0.005mm (or 5.0 μm).
7. Finish the wizard. The XY stage will now appear in your device list and the Micro-Manager Stage Control window.

## How to use it
- **Stage Control Panel**: Once installed, you can open Micro-Manager's Stage Control window and click the directional arrows to jog the XY axes.
- **Scripting/BeanShell**: The stage can be accessed like any normal XY stage using the MMCore API.
  ```java
  mmc.setXYPosition("GRBL_XY_Stage", 1000.0, 500.0); // Move to X=1000um, Y=500um
  ```
- **Homing**: If your GRBL setup has homing switches and homing sequences enabled (`$22=1` in GRBL config), you can send a hardware Home command via the software.
  
## How to Recompile the DLL

If you need to make modifications to the `GRBLStage.cpp` source code, you must recompile the C++ payload into the dynamically linked library (.dll) parsed by Micro-Manager.

1. **Requirements:** Visual Studio (with Desktop Development with C++ workloads installed).
2. **MSBuild Method (Command Line):**
   Open the Developer Command Prompt for Visual Studio and run the MSBuild utility against the micromanager solution:
   ```cmd
   "C:\Program Files\Microsoft Visual Studio\18\Community\MSBuild\Current\Bin\MSBuild.exe" .\micromanager.sln /t:GRBLStage "/p:Configuration=Release;Platform=x64" /m
   ```
   *(Ensure you substitute the correct path to your MSBuild executable if your Visual Studio version/year differs).*
3. **Visual Studio IDE Method:** 
   Open `micromanager.sln` inside Visual Studio. Select the `GRBLStage` project in the Solution Explorer. Select `Release` and `x64` in the build configuration dropdown. Right-click the project and hit **Build**.
4. **Deploying the compiled DLL:**
   The output compile artifact will be located in relative path `mmCoreAndDevices\build\Release\x64\mmgr_dal_GRBLStage.dll`.
   Copy this newly built file directly into your target Micro-Manager installation root folder (e.g., `C:\Program Files\Micro-Manager-2.0`), replacing the old version, and restart Micro-Manager.