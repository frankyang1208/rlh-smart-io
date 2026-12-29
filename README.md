# STM32MP135 Yocto Industrial Smart I/O Platform

## Overview

This repository contains an embedded Linux platform for industrial Smart I/O devices based on the STMicroelectronics STM32MP135 ARM processor and the Yocto Project.

The platform supports five digital and analog I/O product families. Each family has a Simple Feature version and a Full Feature version. Full Feature products provide industrial IoT communication capabilities, with scheduling and programmable logic engine functionality on output-capable devices.

## Common Platform Architecture

```text
+-----------------------------------------------------------+
|                   Industrial Applications                 |
| Digital Input | Digital Output | BIDI | Analog In / Out  |
+-----------------------------------------------------------+
|                     Application Layer                     |
|  Signal Acquisition | Output Control | Monitoring         |
|  MQTT | DDS | OPC UA | Scheduling | Logic Engine*         |
+-----------------------------------------------------------+
|                  Embedded Linux Platform                  |
|       Linux Kernel | Device Drivers | System Services      |
+-----------------------------------------------------------+
|                       STM32MP135 SoC                       |
|                  ARM Cortex-A7 Processor                   |
+-----------------------------------------------------------+
|                Product-Specific I/O Hardware              |
|       Digital Input/Output | Analog Input/Output          |
+-----------------------------------------------------------+

*Protocol, scheduling, and logic engine availability depends
 on the selected product family and feature version.
```

The common embedded Linux platform is built and customized using Yocto. Product-specific applications and their build integration are maintained through custom application recipes.

## Product Portfolio

| Project | Channel Configuration | Simple Feature Version | Full Feature Version |
| --- | --- | --- | --- |
| 8-Channel Digital Input (DI) | 8 digital inputs | Core digital input functionality | MQTT, DDS, OPC UA, and additional features |
| 8-Channel Digital Output (DO) | 8 digital outputs | Core digital output functionality | MQTT, DDS, OPC UA, scheduling, and logic engine |
| Digital BIDI | 4 digital inputs + 4 digital outputs | Core bidirectional digital I/O functionality | MQTT, DDS, OPC UA, scheduling, and logic engine |
| 4-Channel Analog Input (AI) | 4 analog inputs | Core analog input functionality | MQTT, DDS, OPC UA, and additional features |
| 4-Channel Analog Output (AO) | 4 analog outputs | Core analog output functionality | MQTT, DDS, OPC UA, scheduling, and logic engine |

The platform comprises five product families and ten product/feature configurations.

### 1. 8-Channel Digital Input

- Acquisition and monitoring of eight digital input channels.
- Simple Feature version: core input functionality.
- Full Feature version: industrial IoT integration using MQTT, DDS, OPC UA, and additional supported features.

### 2. 8-Channel Digital Output

- Control of eight digital output channels.
- Simple Feature version: core output functionality.
- Full Feature version: industrial IoT communication, scheduled output operations, and programmable logic engine functionality.

### 3. 4-Channel Bidirectional Digital I/O (BIDI)

- Four digital input channels and four digital output channels in a single device.
- Simple Feature version: core digital input and output functionality.
- Full Feature version: MQTT, DDS, OPC UA, scheduling, and programmable logic engine functionality.

### 4. 4-Channel Analog Input

- Acquisition and monitoring of four analog input channels.
- Simple Feature version: core analog input functionality.
- Full Feature version: industrial IoT communication using MQTT, DDS, OPC UA, and additional supported features.

### 5. 4-Channel Analog Output

- Control of four analog output channels.
- Simple Feature version: core analog output functionality.
- Full Feature version: MQTT, DDS, OPC UA, scheduled output operations, and programmable logic engine functionality.

## Feature Versions

| Capability | Simple Feature | Full Feature |
| --- | --- | --- |
| Product-specific digital/analog I/O | Supported | Supported |
| MQTT | — | Supported |
| DDS (Data Distribution Service) | — | Supported |
| OPC UA (Open Platform Communications Unified Architecture) | — | Supported |
| Scheduling | — | Output-capable product families |
| Programmable logic engine | — | Output-capable product families |

A dash indicates that the feature is not specified for the Simple Feature version. This table identifies the principal features, not an exhaustive specification of every firmware or software component.

## Yocto Embedded Linux Development

### Application Recipes

The custom RLH application recipes are located in the `meta-myir-st/recipes-rlh` directory on the `smart-io-2026-01-09` branch:

[Browse RLH application recipes](https://github.com/frankyang1208/rlh-smart-io/tree/smart-io-2026-01-09/meta-myir-st/recipes-rlh)

```text
rlh-smart-io/
└── meta-myir-st/
    └── recipes-rlh/
        └── Custom Smart I/O application recipes
```

The Yocto development approach separates the base embedded Linux environment from product-specific application integration.

### Development and Build Workflow

```text
STM32MP135 Target Hardware
            |
      Yocto BSP / Layers
            |
 Custom RLH Application Recipes
            |
   Product / Feature Selection
            |
       BitBake Build
            |
 Embedded Linux Image and Packages
            |
 Device Deployment and Verification
```

This is a high-level workflow. Use the machine configuration, build environment, image target, and deployment instructions appropriate to the selected branch and device.

## Technology Stack

| Component | Technology |
| --- | --- |
| Target processor | STM32MP135 |
| Processor architecture | ARM Cortex-A7 |
| Operating system | Embedded Linux |
| Linux distribution build system | Yocto Project / BitBake |
| Application integration | Custom RLH Yocto recipes |
| Industrial IoT protocols | MQTT, DDS, OPC UA |
| Application functionality | Digital/analog I/O, scheduling, programmable logic engine |

## Engineering Scope

The platform brings together the following embedded systems development disciplines:

- Embedded Linux system development and Yocto-based customization.
- Application recipe development, package integration, and device-specific software configuration.
- Digital and analog I/O acquisition, monitoring, and output control.
- Industrial communication and application-layer protocol integration.
- Scheduling and programmable logic engine functionality for output-capable products.
- Hardware/software integration and device-level functional verification.
- Software maintenance across multiple product families and feature configurations.

## Applications

- Industrial automation and remote I/O
- Industrial IoT and edge devices
- Digital status monitoring and output control
- Analog signal acquisition and control
- Distributed industrial monitoring and data exchange

## Source Repository

[rlh-smart-io](https://github.com/frankyang1208/rlh-smart-io)
