# Wifi-Halow-Remote-Magnetometer


**University of Scranton · Computer Engineering Capstone ·
**Team:** Jeremy Erhardt  
**Project:** Evaluation of RF Backhaul Options for Fielded Dataloggers  
**Application partner:** FieldKit

## Overview

This project investigates Wi-Fi HaLow as a wireless backhaul method for collecting environmental sensor data in remote locations. The proposed system connects a field-deployed magnetometer to an internet-connected gateway using a direct wireless link.

The remote node will operate independently of grid power using a solar panel and rechargeable battery. Development focuses on reliable data delivery, practical communication range, power consumption, and outdoor deployment.

## Project Objectives

- Integrate a magnetometer, microcontroller, and Wi-Fi HaLow radio.
- Establish a direct wireless connection between the remote sensor node and gateway.
- Evaluate communication over distances approaching **3 km**, subject to terrain, vegetation, antenna placement, and operating conditions.
- Support sensor reporting approximately **once per 20 minutes**.
- Develop a solar-powered battery system for the remote node.
- Protect field electronics with a weather-resistant enclosure.
- Document design decisions and measured performance.

**Range and reporting interval are design targets. They have not yet been validated through field testing.**

## System Architecture

### Remote Sensor Node

The remote microcontroller collects magnetometer readings and transfers them to the Wi-Fi HaLow radio. A omni-directional antenna will be utilized for communication to the gateway.

The power system consists of a solar panel, charge controller, battery, fuse protection, and voltage regulator.

### Gateway

A compatible Wi-Fi HaLow gateway receives sensor packets through an omnidirectional antenna. A connected host forwards the received data to a computer or internet service for storage and analysis.

The gateway host, internet connection, and forwarding software will be finalized during integration.

## Proposed Hardware

| Subsystem | Proposed approach |
|---|---|
| Sensor | Sponsor-provided magnetometer |
| Microcontrollers | Seeed Studio XIAO ESP32S3 |
| Wireless radios | Wio WM6180 Wi-Fi HaLow modules |
| Remote antenna | Outdoor omnidirectional antenna |
| Gateway antenna | Outdoor omnidirectional antenna |
| Remote power | Solar panel with rechargeable battery |
| Voltage regulation | Regulated 5 V supply for electronics |
| Outdoor protection | Weather-resistant enclosure and sealed cable entries |

Component selections remain subject to compatibility checks, power measurements, availability, and budget. Radio operating modes and firmware support must be verified before finalizing the gateway configuration.

## Current Status

The project is in the research and system-planning stage.

Completed planning work includes:

- Evaluating alternative RF backhaul methods.
- Establishing an initial system architecture.
- Developing a test scenario to pass data from remote to gateway.
- Discussing project requirements with FieldKit and the magnetometer developer.

Hardware integration, measured power consumption, and outdoor range testing remain upcoming work.

## Repository Organization

The repository will be organized as follows as development progresses:

| Directory | Contents |
|---|---|
| `firmware/sensor-node/` | Sensor acquisition and remote-node communication code |
| `firmware/gateway/` | Gateway reception and data-forwarding code |
| `hardware/` | Wiring diagrams, pin assignments, and antenna connections |
| `power/` | Power budget, solar sizing, and battery calculations |
| `bom/` | Bill of materials, quantities, prices, and supplier links |
| `docs/` | Requirements, research, design decisions, and progress reports |
| `tests/` | Test procedures, measurements, and analysis |

## Development Plan

- [ ] Finalize measurable system requirements.
- [ ] Verify radio compatibility and gateway operating mode.
- [ ] Finalize the bill of materials.
- [ ] Establish a bench connection between the radios.
- [ ] Integrate magnetometer data acquisition.
- [ ] Implement packet formatting and gateway forwarding.
- [ ] Measure average and peak power consumption.
- [ ] Assemble and verify the solar and battery system.
- [ ] Install electronics in the outdoor enclosure.
- [ ] Conduct outdoor range and reliability testing.
- [ ] Document results and remaining limitations.

## Testing and Evaluation

| Characteristic | Planned evaluation |
|---|---|
| RF output power | Record configured power and verify using suitable equipment where available |
| Data throughput | Measure successfully delivered application data per second |
| Packet delivery | Compare transmitted and received packet counts |
| DC input power | Measure voltage and current during startup, idle, sensing, and transmission |
| Effective range | Test delivery reliability at documented distances |
| Outdoor protection | Inspect enclosure sealing and evaluate resistance to expected field conditions |

Test records will include hardware revisions, firmware versions, antenna placement, radio settings, terrain, vegetation, and weather conditions.

## Design Considerations

- **Radio operation:** Configure equipment and antennas within applicable FCC requirements and device authorization conditions.
- **Power availability:** Account for seasonal sunlight, battery capacity, regulator losses, and actual operating duty cycle.
- **Outdoor installation:** Secure antennas and enclosures, seal cable entries, and provide strain relief.
- **Data reliability:** Use packet identifiers and timestamps where available to identify missing or duplicate readings.
- **Credentials:** Keep Wi-Fi passwords, API keys, and other secrets outside version-controlled files.

## Documentation and Results

This repository will serve as the development record for the capstone. Design changes, firmware revisions, test procedures, and measured results will be added as work progresses.

The final evaluation will assess whether Wi-Fi HaLow provides a practical backhaul option for the intended remote sensing application.