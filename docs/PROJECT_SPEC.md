# MallOS project specification

This is the technical proposal with identifying details removed.
For implementation status, review the [M7.2 gallery and measurements](M72_REPORT.md)
and [test report](TEST_REPORT.md). The original proposal remains local.

# Contents

The sections below follow the structure requested for the Operating
Systems Lab proposal. Section 20 contains the minimum viable
demonstration (MVD) that the group commits to deliver, and Section 21
lists the technical limits and project risks.

> 1 Executive Summary
>
> 2 Problem Statement
>
> 3 Project Vision
>
> 4 Aim and Objectives
>
> 5 Existing System Limitations
>
> 6 Proposed Solution
>
> 7 Unique Features
>
> 8 System Architecture
>
> 9 Detailed Module Descriptions
>
> 10 Operating System Concepts and Implementation
>
> 11 Tools and Technologies
>
> 12 GUI Design
>
> 13 Functional Requirements
>
> 14 Non-Functional Requirements
>
> 15 Security and Safety Considerations
>
> 16 Development Methodology
>
> 17 Testing and Evaluation
>
> 18 Group Work Distribution
>
> 19 Project Timeline
>
> 20 Expected Deliverables
>
> 21 Technical Limitations and Risks
>
> 22 Future Enhancements
>
> 23 GitHub Reference Projects and Standards
>
> 24 Conclusion

# 1 Executive Summary

**MallOS** is a proposed bootable, networked operating system that is
purpose-built to coordinate the digital operations of a shopping mall.
Instead of running a building-management application on top of Windows
or Linux, MallOS is a genuine x86-64 operating system with its own
bootloader configuration, kernel, memory manager, scheduler, drivers,
file system, network stack and graphical shell. Each authorised mall
computer boots directly into MallOS and joins a private mall network,
where it communicates with a central **MallOS Core Server** that
provides authentication, the device registry, the event bus, the central
database and audit logging.

Mall operators today typically run separate, unconnected tools for CCTV,
door access, electrical monitoring, lighting, public-address
announcements, tenant records and retail inventory. MallOS proposes to
bring these functions into a single role-based control-room environment,
with an interactive floor map as its central navigation device. Physical
infrastructure is reached through a **Device Gateway Layer** that uses
documented protocols (for example Modbus TCP) through vendor-specific
adapters. We do not claim universal compatibility with commercial
equipment.

The project is designed as a university Operating Systems Lab project.
Its primary academic purpose is to demonstrate thirteen core
operating-system concepts through working code: boot process, kernel
initialisation, processes, threads, CPU scheduling, memory management,
interrupts, device and I/O management, file systems, networking,
inter-process communication, synchronisation, and protection. Mall
management is the application domain that gives these concepts a
coherent, realistic purpose.

The prototype will be developed on Windows (using WSL2 and QEMU) and
demonstrated on several MallOS virtual machines: one Core Server and
multiple role-specific workstations. Field devices (cameras, door
controllers, power meters, lighting controllers and a PA controller)
will be **simulated** by a host-side simulator suite, while the gateway
interfaces are designed so that real devices can be attached later.
Booting on physical hardware is a stretch goal, not a committed
deliverable.

**Table 1.1 Project at a glance**

| **Item**                     | **Summary**                                                                                                                                |
|------------------------------|--------------------------------------------------------------------------------------------------------------------------------------------|
| **Project**                  | MallOS: Unified Smart Shopping Mall Operating System                                                                                       |
| **Type**                     | Bootable, networked, role-based operating environment (appliance-style OS)                                                                 |
| **Target architecture**      | x86-64, UEFI boot via the Limine bootloader; developed and tested in QEMU virtual machines                                                 |
| **Implementation languages** | C (kernel and user space), x86-64 assembly (NASM / inline), small host-side tooling in Python                                              |
| **Node roles**               | Core Server; workstations for Administrator, Mall Manager, Security Operator, Facilities Operator, Tenant                                  |
| **Interface**                | Framebuffer-based graphical shell (MallShell) running inside MallOS: dark enterprise control-room theme                                    |
| **Field devices**            | Simulated in the prototype; gateway adapters designed for Modbus TCP, camera streams, access controllers, KNX/DALI gateways and SIP/RTP PA |
| **Core OS concepts**         | 13 concepts mapped to concrete subsystems (Section 10)                                                                                     |
| **Planned duration**         | 16 weeks, 7 milestones (Section 19)                                                                                                        |
| **Honesty statement**        | Nothing in this proposal is claimed as completed or hardware-tested. Simulation is clearly separated from real integration.                |

# 2 Problem Statement

A modern shopping mall is a small city under one roof. Its operations
depend on many technical systems that are usually procured from
different vendors, installed at different times and managed by different
teams:

- **CCTV surveillance:** a video management system, usually on a
  dedicated workstation.

- **Door and access control:** controller software for staff doors,
  shutters and restricted rooms.

- **Electricity and power monitoring:** meters and energy dashboards,
  often reviewed manually.

- **Lighting:** building-automation or standalone lighting controllers
  with schedules.

- **Public-address (PA) systems:** amplifier controllers and paging
  stations.

- **Shop and tenant management:** spreadsheets or standalone
  property-management software.

- **Retail inventory:** each shop's own tools, with no common view where
  permitted.

- **Maintenance and facilities:** separate ticketing or paper-based
  logs.

Because these systems are disconnected, an operator who needs to respond
to one event (for example, a reported forced-open door on Level 1) may
have to check a camera in one application, look up the shop in another,
find the door in a third, and make an announcement in a fourth. There is
no single timeline of events, no shared incident record, and
inconsistent user management and audit trails across tools.

The problem addressed by this project is therefore twofold: (1)
**operational**, because mall staff lack one coherent, role-aware
environment in which infrastructure, security and retail information are
correlated by physical location; and (2) **educational**, because the
group must demonstrate fundamental operating-system engineering rather
than application development alone.

# 3 Project Vision

MallOS aims to be a purpose-built operating system for the mall's
operations staff: a machine that powers on and shows only the tools its
operator needs, connected to every other MallOS machine and to the
mall's infrastructure through a controlled, audited path. The long-term
vision is a single, secure operating environment in which the physical
building, its security systems and its tenants are represented on one
live map.

**Table 3.1 Guiding principles**

| **Principle**                | **Meaning for the project**                                                                                                                                                                            |
|------------------------------|--------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------|
| **Genuine operating system** | MallOS boots on its own (UEFI + Limine), runs its own kernel and user-space processes, and draws its own GUI to the framebuffer. It is not a Windows application, a website or a simulator of an OS.   |
| **Appliance-style design**   | A workstation boots straight into its role-specific shell. There is no general-purpose desktop, browser or package installer, which reduces the attack surface and keeps operators focused.            |
| **Honest simulation**        | Where physical devices are unavailable, simulators stand in. Simulated and real data paths are labelled as such in documentation and in the interface.                                                 |
| **Security by design**       | Authenticated workstations, encrypted transport, role-based access control, least privilege and tamper-evident audit logging are part of the architecture from the first design, not added afterwards. |
| **Safety first**             | MallOS never replaces or overrides independent fire-alarm, emergency-exit or other life-safety systems. Such devices are read-only or excluded.                                                        |
| **Modularity**               | Every device family sits behind a gateway adapter interface, so new protocols can be added without changing the kernel or the shell.                                                                   |

# 4 Aim and Objectives

## 4.1 Aim

To design and implement a bootable, multi-node x86-64 operating system,
**MallOS**, that demonstrates core operating-system concepts while
providing a unified, role-based and secure environment for monitoring
and coordinating a shopping mall's security, facilities, shops and
retail operations.

## 4.2 Objectives

**Table 4.1 Project objectives and success measures**

| **ID** | **Objective**                                                                   | **Success measure**                                                                                          |
|--------|---------------------------------------------------------------------------------|--------------------------------------------------------------------------------------------------------------|
| O1     | Build a bootable MallOS image (UEFI, Limine) for x86-64                         | Image boots in QEMU to the login screen and prints a boot log on the serial console                          |
| O2     | Implement kernel foundations: interrupts, physical/virtual memory, heap, timer  | Kernel self-tests pass; page-fault and timer interrupts are handled correctly                                |
| O3     | Implement processes, threads, preemptive scheduling and system calls            | Multiple user-mode processes run concurrently; scheduler statistics visible in a diagnostics screen          |
| O4     | Implement synchronisation and IPC primitives                                    | Producer/consumer event queue and shared device registry operate without races under stress tests            |
| O5     | Implement drivers, a file system and a framebuffer GUI                          | Keyboard, mouse, disk and network operate; MallShell renders at interactive speed                            |
| O6     | Implement networking and an authenticated, encrypted channel between nodes      | Workstation authenticates to the server and exchanges encrypted messages; unauthenticated nodes are rejected |
| O7     | Implement the Core Server services (auth, registry, event bus, database, audit) | Events and state changes propagate to all connected workstations                                             |
| O8     | Implement mall modules against simulated devices through gateway adapters       | Command Center, CCTV, doors, energy, lighting, PA, shops and inventory work in the demonstration             |
| O9     | Enforce role-based access control and audit logging                             | Each role sees and does only what its permissions allow; privileged actions are logged                       |
| O10    | Demonstrate resilience across multiple VMs                                      | Disconnected workstations and devices are shown as offline or stale and resynchronise after recovery         |

# 5 Existing System Limitations

The following limitations describe the general situation in many malls
that use independent subsystems. They are not criticisms of any single
product, and individual commercial building-management systems (BMS) may
already address some of them.

**Table 5.1 Limitations of disconnected systems and the MallOS
response**

| **Area**                 | **Typical current practice**                     | **Limitation**                                              | **MallOS response**                                                       |
|--------------------------|--------------------------------------------------|-------------------------------------------------------------|---------------------------------------------------------------------------|
| **Interfaces**           | Separate application per subsystem               | Operators switch tools during incidents; training overhead  | One shell with common navigation and floor-map context                    |
| **Event correlation**    | Each system keeps its own log                    | No unified timeline; incident reconstruction is slow        | Central event bus and incident records with timestamps                    |
| **Identity**             | Per-system user accounts                         | Inconsistent permissions, orphaned accounts                 | Single authentication and role model on the Core Server                   |
| **Auditability**         | Varies by product                                | Footage access and privileged commands may not be traceable | Central, append-only audit log for privileged actions                     |
| **Workstation security** | General-purpose PCs with many installed programs | Large attack surface; users can run arbitrary software      | Appliance-style OS that runs only MallOS components                       |
| **Network**              | Often a flat network                             | Compromise of one device can reach others                   | Segmented workstation LAN and device LAN, bridged only by the Core Server |
| **Tenant data**          | Spreadsheets or separate tools                   | Shops cannot be isolated cleanly from each other            | Per-shop inventory access enforced by the server                          |
| **Fault visibility**     | Often shows last-known value as if current       | Stale data can mislead operators                            | Explicit ONLINE / STALE / OFFLINE / FAULT states with ages                |

# 6 Proposed Solution

MallOS is proposed as a distributed operating environment of three
cooperating parts: **workstations** that boot into role-specific
dashboards, a **Core Server** that holds authoritative state and
enforces policy, and a **Device Gateway Layer** that translates between
MallOS and field equipment. All parts run the same MallOS kernel; a
Limine boot entry and a node configuration file decide whether a machine
starts in server or workstation role.

## 6.1 Why a custom operating system?

A reasonable question is why this system is not simply a web application
on Linux. For commercial deployment, that is indeed the common approach,
and we acknowledge this openly. For this project the decision is
academic: the course objective is to build and understand
operating-system internals. Choosing a purpose-built OS also yields a
design argument that remains valid beyond the lab, namely an
appliance-style workstation with a minimal trusted computing base, no
arbitrary software execution and a single, auditable communication path.

**Table 6.1 Scope boundaries: what MallOS is and is not**

| **MallOS is**                                               | **MallOS is not**                                                         |
|-------------------------------------------------------------|---------------------------------------------------------------------------|
| A bootable x86-64 operating system written for this project | A Windows, Linux or browser application                                   |
| A role-based control environment for mall operations        | A general-purpose desktop OS                                              |
| Designed around documented protocols and gateway adapters   | Automatically compatible with every camera, door controller or meter      |
| Demonstrated with simulated devices in the prototype        | Hardware-tested or certified for real deployment                          |
| Subject to least-privilege access and audit logging         | A replacement for fire-alarm, emergency-exit or other life-safety systems |

# 7 Unique Features

The uniqueness of MallOS does not lie in the fact that it manages a
mall; many products do. It lies in **how** the functions are integrated:

- **Operating system and application as one design.** The kernel,
  security model, IPC and GUI are designed together for the
  mall-operations use case, for example role identity is a kernel-level
  process attribute, not only an application setting.

- **Boot-to-role workstations.** Each machine powers on directly into
  the shell for its assigned role, with no general-purpose desktop.

- **Location-centred interaction.** The interactive floor map links
  cameras, doors, meters, lighting groups, PA zones and shops. Selecting
  a floor or zone reveals everything located there.

- **Unified event timeline and incident record.** Door, camera, power
  and network events share one bus, one time base and one audit trail.

- **Explicit data freshness.** Devices and workstations are shown as
  online, stale, offline or faulted, with the age of the last report, so
  operators never mistake old data for live data.

- **Segmented networks by design.** Workstation LAN and device LAN meet
  only at the Core Server, which authenticates, authorises, logs and
  forwards.

- **Safety-aware command pipeline.** Devices flagged as life-safety are
  rejected at the server and cannot be commanded from any workstation.

- **Built-in OS diagnostics.** A Settings \> System Diagnostics screen
  shows process lists, scheduler queues, memory usage and network
  statistics, turning the product into a live demonstration of OS
  concepts.

# 8 System Architecture

## 8.1 Distributed architecture overview

Figure 8.1 shows the three-tier structure. Workstations never talk to
field devices directly. All device access passes through the Core
Server's Gateway Manager, which applies role-based access control,
safety rules and audit logging.

<img src="media/image1.png" title="architecture.png"
style="width:5.83333in;height:5.1875in" alt="architecture.png" />

*Figure 8.1 MallOS distributed architecture (workstations, Core Server,
device gateway layer)*

## 8.2 Node roles

**Table 8.1 Node roles and responsibilities**

| **Node**                 | **Responsibilities**                                                                                                                                                                                                              | **Key components**                                                                                                     |
|--------------------------|-----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------|------------------------------------------------------------------------------------------------------------------------|
| **Core Server**          | Central authentication; device and workstation registry; user and permission management; shared event management; central database; network coordination; audit logging; synchronisation between workstations; gateway management | coreserverd, MallDB, authd, logd, gatewayd with adapters; same kernel in server role                                   |
| **Workstation**          | Boots into MallOS; authenticates device and user; shows role-specific dashboard; caches recent state; reports heartbeat; resynchronises after outages                                                                             | MallShell, netd, syncd, authd (local session), logd; same kernel in workstation role                                   |
| **Device Gateway Layer** | Translates between MallProto commands/events and device protocols; reports health; applies protected-device rules                                                                                                                 | Adapter interface; Modbus TCP, camera, access-control, lighting and PA adapters; host-side simulators in the prototype |

## 8.3 Layered software architecture of a MallOS node

<img src="media/image2.png" title="layers.png"
style="width:5.41667in;height:4.03125in" alt="layers.png" />

*Figure 8.2 Layered architecture of a single MallOS node*

Applications and services run in user space (ring 3) as separate
processes with their own address spaces. They reach the kernel only
through the system-call interface, which checks the caller's identity,
role and capabilities and records audit events for privileged
operations. User-space services communicate through kernel IPC; network
sockets are provided by the kernel's network subsystem, while TLS is
provided by a user-space library.

## 8.4 Boot and initialisation

<img src="media/image3.png" title="boot.png"
style="width:5.83333in;height:2.76042in" alt="boot.png" />

*Figure 8.3 Boot sequence from firmware to role-specific shell*

The machine firmware (UEFI; OVMF in QEMU) loads the Limine bootloader
from the EFI System Partition. Limine presents a boot menu, loads the
kernel ELF into the higher half and supplies the kernel with a memory
map, framebuffer description, higher-half direct-map offset, ACPI RSDP
pointer and any boot modules (such as an initial RAM disk) through the
Limine boot protocol. The kernel then initialises hardware in dependency
order and finally starts the first user process, **init**, which
launches the role-appropriate services.

## 8.5 Network design

- **Two logical segments.** The \_workstation LAN\_ connects
  workstations to the Core Server. The \_device LAN\_ connects the Core
  Server's Gateway Manager to field devices or simulators. Workstations
  have no route to the device LAN.

- **Addressing.** The prototype uses static IPv4 addresses from a
  private range defined in each node's configuration file. DHCP is
  optional and not required.

- **Transport.** Workstation-to-server traffic uses TCP carrying the
  MallProto application protocol inside a TLS session with mutual
  authentication (device certificate on the workstation, server
  certificate pinned in the workstation image). Device-side traffic uses
  each device family's own protocol (for example Modbus TCP on its
  standard port) and is isolated on the device LAN.

- **Virtual network for testing.** Several QEMU virtual machines will be
  linked on one virtual LAN (for example through QEMU socket or TAP
  networking). The exact topology will be validated in the first-phase
  spike; fall-back options are documented in Section 21.

## 8.6 MallProto application protocol

MallProto is a compact, versioned, length-prefixed message protocol
designed for this project. Each message carries a version, type,
sequence number and payload. The server assigns every event a
monotonically increasing global sequence number, which allows
workstations to request "everything after sequence N" when they
reconnect.

**Table 8.2 MallProto message families (planned)**

| **Message**              | **Direction**          | **Purpose**                                                                                                       |
|--------------------------|------------------------|-------------------------------------------------------------------------------------------------------------------|
| **HELLO / AUTH**         | WS to server           | Device authentication, then user login using a password verified against a salted, memory-hard hash on the server |
| **HEARTBEAT**            | Both                   | Liveness and clock sample; sent every few seconds; used to detect stale/offline nodes                             |
| **SUBSCRIBE**            | WS to server           | Register interest in event topics permitted for the logged-in role                                                |
| **EVENT**                | Server to WS           | Device change, alert, incident, access event or audit notification, with global sequence number                   |
| **SYNC_REQ / SYNC_RESP** | WS to server / reverse | Catch up on events after a given sequence number following reconnection                                           |
| **COMMAND / RESULT**     | WS to server / reverse | Privileged operation (for example light group on/off, door command, PA announcement) and its outcome              |
| **QUERY / RESPONSE**     | WS to server / reverse | Read shops, inventory, reports, floor-map data                                                                    |
| **ACK / ERROR**          | Both                   | Delivery confirmation and structured error codes (permission denied, device offline, protected device)            |

## 8.7 Device and node state model

**Table 8.3 Freshness states shown for every device and workstation**

| **State**   | **Meaning**                                    | **Default rule (configurable)**                         | **UI indicator**              |
|-------------|------------------------------------------------|---------------------------------------------------------|-------------------------------|
| **ONLINE**  | Recent valid report received                   | Last report within 1x reporting interval                | Green                         |
| **STALE**   | Reports late; value may be outdated            | No report for more than 2x interval                     | Amber, with age shown         |
| **OFFLINE** | Device or controller unreachable               | No report for more than 6x interval, or connection lost | Grey, last-known value dimmed |
| **FAULT**   | Device itself reports an error or forced event | Fault flag or forced-open event received                | Red, raises alert             |
| **UNKNOWN** | Registered but never seen                      | No report since registration                            | Hollow marker                 |

## 8.8 Core data model

**Table 8.4 Principal entities stored by the Core Server (MallDB)**

| **Entity**          | **Key attributes**                                                                                                  |
|---------------------|---------------------------------------------------------------------------------------------------------------------|
| **User**            | id, username, password hash + salt, role, enabled, last login                                                       |
| **Workstation**     | id, name, assigned role, certificate fingerprint, last seen, state                                                  |
| **Floor / Zone**    | id, name, level, map geometry, parent zone                                                                          |
| **Device**          | id, type (camera, door, meter, light group, PA zone), vendor adapter, zone, protected flag, state, last report time |
| **Event**           | global sequence number, timestamp, source device or node, type, severity, payload                                   |
| **Incident**        | id, opened/closed time, severity, linked events, linked cameras and doors, assigned operator, notes                 |
| **Meter reading**   | meter id, timestamp, power (kW), energy counter (kWh)                                                               |
| **Shop / Tenant**   | id, name, shop number, floor, location on map, category, contacts, operating hours, status, tenant account          |
| **Product / Stock** | id, shop id, name, SKU, category, price, quantity, low-stock threshold                                              |
| **Audit record**    | sequence, timestamp, user, workstation, action, target, result, previous-record hash (hash chain)                   |

## 8.9 Privileged command path

<img src="media/image4.png" title="cmdflow.png"
style="width:5.83333in;height:2.1875in" alt="cmdflow.png" />

*Figure 8.4 Command path from operator action to audited device command*

A command is first checked locally for responsiveness and then
re-checked by the server, which is the authoritative policy decision
point. The server also rejects commands for devices flagged as
life-safety or read-only, and every attempt (successful or not)
generates an audit record.

# 9 Detailed Module Descriptions

Each module is a MallShell screen backed by services on the Core Server.
Descriptions below state what is **planned**. The final line of each
module states how it will be realised in the academic prototype, so that
simulated and future real-device capability are never confused.

## 9.1 Module 1: Main Mall Command Center

**Purpose.** A single overview screen that shows the operational state
of the whole mall and serves as the entry point to every other module.

**Planned functions.**

- Overall status banner, active incidents, system alerts and network
  connectivity.

- Key indicators: connected workstations, active cameras, door and
  access-point status, current power consumption, lighting status and
  device health.

- Interactive floor plans (basement, levels, food court, parking).
  Selecting a floor or zone lists the devices and shops located there.

- Navigation rail with the twelve required sections: Overview, Security,
  CCTV, Doors, Energy, Lighting, PA Zones, Shops, Inventory, Incidents,
  Reports and Settings (visibility depends on role).

**Integration approach.** Data comes from the server's device registry
and event bus; floor maps are data-driven (geometry and device anchors
stored in MallDB), so a different mall can be loaded without code
changes.

**Prototype scope.** Implemented for one sample mall with three levels,
one basement parking level and a food court, using simulated devices.

## 9.2 Module 2: CCTV and Security Management

**Purpose.** Provide camera visibility, health monitoring and an
auditable security-incident workflow.

**Planned functions.**

- Live feeds where supported, camera directory by floor and location,
  online/offline status, signal-loss alerts.

- Incident reporting with timestamps, history and links from incidents
  to cameras and floor-plan locations.

- Role-based footage access; every footage view and export is written to
  the audit log.

**Integration approach.** The target protocols are RTSP for streaming
and ONVIF for discovery and control on compatible devices. Decoding
compressed H.264/H.265 video inside a student kernel is outside
realistic scope, so the camera adapter will ingest simple frame streams
(for example MJPEG over HTTP or UDP frame packets), and real RTSP/ONVIF
cameras would be attached through a transcoding gateway process.

**Prototype scope.** Simulated cameras generate animated frames with
timestamps at low frame rate and low resolution; fault injection
simulates signal loss. No physical camera is claimed to have been
tested.

## 9.3 Module 3: Door and Access Management

**Purpose.** Display and, where permitted, command doors and access
points, and keep a complete action history.

**Planned functions.**

- List of registered doors with open/closed and locked/unlocked state
  where reported; controller offline state.

- Detection of reported forced-open events; access events from the
  controller; history of all commands.

- Authorised commands (for example lock/unlock a staff door) sent
  through compatible controllers after confirmation.

**Integration approach.** A door adapter interface exposes read state,
subscribe to events and command. Controller-specific protocols are
implemented as adapters. Emergency exits and fire-safety release
circuits are flagged **protected** and are monitor-only; MallOS never
bypasses them.

**Prototype scope.** Simulated door controller over TCP with scripted
forced-open and offline scenarios.

## 9.4 Module 4: Power and Energy Management

**Purpose.** Monitor electricity consumption by floor and zone and raise
alerts on abnormal usage.

**Planned functions.**

- Real-time power readings, floor-wise and zone-wise consumption,
  historical charts.

- Abnormal-consumption alerts using configurable thresholds and a
  moving-average baseline.

- Meter connectivity status; daily and monthly energy reports.

**Integration approach.** Modbus TCP is a published, simple
request/response protocol (MBAP header over TCP, port 502 by default;
function codes such as 0x03 and 0x04 for reading registers). The group
will implement a Modbus TCP client in the gateway. Register maps differ
between meter models, so each meter model needs a register-map profile.

**Prototype scope.** A host-side Modbus TCP meter simulator provides
readings with daily load patterns and injectable spikes.

## 9.5 Module 5: Lighting Management

**Purpose.** View and control lighting groups by floor and zone,
including schedules.

**Planned functions.**

- Lighting groups with current state, authorised on/off commands,
  dimming where available.

- Scheduled lighting profiles (for example opening, closing, night
  mode), controller connectivity tracking, operation logs.

**Integration approach.** KNX and DALI are normally reached through a
gateway: KNX via a KNXnet/IP interface, DALI via a DALI gateway or
controller. MallOS will define a lighting adapter interface and
implement a simulated adapter; KNXnet/IP is the first real-protocol
candidate if time permits. Emergency lighting circuits are excluded from
control.

**Prototype scope.** Simulated lighting controller with on/off and
dimming levels; schedules are evaluated by the server.

## 9.6 Module 6: Mall Public-Address System

**Purpose.** Select announcement zones and send authorised
announcements, with history.

**Planned functions.**

- Speaker zones by floor, food court and parking; zone selection;
  announcement history; controller connectivity.

- Prototype announcements are pre-defined messages or text announcements
  with priority and zone targeting.

**Integration approach.** Production PA control is usually via a vendor
interface or SIP/RTP paging. The adapter interface supports both, but
the prototype does not stream live voice. MallOS announcements are
always lower priority than the building's emergency voice-evacuation
system.

**Prototype scope.** An isolated test endpoint on the host receives
announcement commands and logs (or plays a tone). No real mall speakers
are used.

## 9.7 Module 7: Shop and Tenant Management

**Purpose.** Maintain the directory of shops and tenants and show them
on the mall map.

**Planned functions.**

- Shop name, number, floor and location, category, contact details,
  operating hours, status, tenant accounts.

- Search and filter; display of shop location on the floor plan.

**Integration approach.** Records are stored in MallDB and served
through QUERY messages; edits require Manager or Administrator
permission.

**Prototype scope.** A seeded dataset of about 30 fictional shops.

## 9.8 Module 8: Retail Inventory Management

**Purpose.** Provide shops with private inventory management under
strict data isolation.

**Planned functions.**

- Product catalogue with name, SKU, category and price; available stock
  and stock updates; low-stock alerts; product search.

- Each shop sees only its own inventory unless explicitly authorised by
  an administrator.

**Integration approach.** The server derives the shop scope from the
authenticated tenant account, not from any value supplied by the client,
so a modified client cannot request another shop's data.

**Prototype scope.** A seeded catalogue for several fictional shops;
low-stock alerts appear on the tenant workstation.

## 9.9 Module 9: User and Security Management

**Purpose.** Manage identities, roles, permissions, sessions and audit
trails.

**Planned functions.**

- Roles: System Administrator, Mall Manager, Security Operator,
  Facilities Operator, Tenant/Shop User.

- Authentication, role-based access control, session management and
  timeout, permission management, audit logs.

- Privileged-action confirmation, and secure network communication.

**Integration approach.** Authentication is verified on the server;
passwords are stored only as salted memory-hard hashes. Permissions are
checked on both client and server, with the server authoritative.

**Prototype scope.** Full implementation of the five roles for the
prototype (see the permission matrix in Section 12).

## 9.10 Module 10: Multi-Computer Network Management

**Purpose.** Register, authenticate, monitor and resynchronise all
MallOS workstations.

**Planned functions.**

- Register workstations and assign roles; connect them to the Core
  Server.

- Synchronise alerts and events; monitor availability and network
  connectivity; detect disconnected workstations.

- Reconnect and resynchronise after network recovery using
  sequence-based catch-up.

**Integration approach.** Workstations are enrolled by an administrator,
who issues a device certificate and assigns a role. Heartbeats drive
availability state (Table 8.3), and SYNC_REQ retrieves missed events
after recovery.

**Prototype scope.** At least one server and three to four workstation
VMs, with a demonstrated disconnect and recovery.

# 10 Operating System Concepts and Implementation

This section connects each required concept to a concrete subsystem and
to a visible behaviour of MallOS. Table 10.1 summarises the mapping;
subsections describe the design.

**Table 10.1 Mapping of OS concepts to MallOS subsystems**

| **\#** | **Concept**                            | **MallOS implementation module**                                      | **Mall-operations purpose**                                      |
|--------|----------------------------------------|-----------------------------------------------------------------------|------------------------------------------------------------------|
| 1      | Bootloader and boot process            | Limine configuration, kernel entry, boot-info parsing                 | Boot directly to the role shell on every node                    |
| 2      | Kernel architecture and initialisation | Monolithic kernel; ordered init stages                                | Predictable, diagnosable start-up                                |
| 3      | Process management                     | PCB, fork-less spawn, ELF64 loader, init                              | Isolate shell, network, auth and audit services                  |
| 4      | Thread management                      | Kernel threads, user threads sharing an address space                 | Concurrent UI, network I/O and rendering                         |
| 5      | CPU scheduling                         | Preemptive multilevel feedback queue                                  | Keep alarms and input responsive over reports                    |
| 6      | Memory management                      | Bitmap frame allocator, 4-level paging, heap, page faults             | Protect services; bound memory per process                       |
| 7      | Interrupt handling                     | IDT, exceptions, timer, keyboard, mouse, NIC, deferred work           | Responsive input and timely packet handling                      |
| 8      | Device and I/O management              | Driver model, PCI, virtio-net, virtio-blk, framebuffer, PS/2          | Reach network, storage, display and input                        |
| 9      | File system                            | VFS, initrd (USTAR), MallFS with block cache and log                  | Store configuration, assets, database and audit log              |
| 10     | Networking                             | virtio-net driver, lwIP, socket syscalls, TLS library                 | Workstation-to-server and server-to-device links                 |
| 11     | Inter-process communication            | Pipes, message queues, shared memory, event bus                       | Shell, netd and logd cooperate without sharing memory by default |
| 12     | Synchronisation                        | Spinlocks, mutexes, semaphores, condition variables, RW locks         | Safe shared device registry and event queues                     |
| 13     | User permissions and protection        | Ring 0/3, NX, per-process address spaces, uid/role/capabilities, ACLs | Least privilege and role-based access                            |

## 10.1 Bootloader and boot process

**Implementation.** MallOS uses the Limine bootloader (UEFI) instead of
writing a bootloader from scratch, so that effort goes into the kernel.
The group will write the Limine configuration with separate entries for
server and workstation roles, define the kernel's Limine request
structures (memory map, framebuffer, higher-half direct map, RSDP,
modules) and implement the kernel entry stub in assembly and C. The
group will document the full chain from firmware, ESP, bootloader and
handoff to the kernel. If time permits, a short legacy-BIOS explanation
covers the classic 512-byte boot sector for comparison.

**Role in MallOS.** Every workstation and the server boots into the
correct role without manual steps. The boot entry passes the role as a
command-line parameter.

**Evidence in the demonstration.** Serial boot log with timestamps, and
a boot-time measurement displayed in System Diagnostics.

## 10.2 Kernel architecture and initialisation

**Implementation.** A monolithic kernel in C with drivers inside the
kernel for simplicity and speed, organised in clear subsystems.
Initialisation proceeds through ordered stages (Figure 8.3), each
reporting success or panicking with a diagnostic message. Assertions, a
kernel logger and a panic screen are included.

**Role in MallOS.** The monolithic design keeps the prototype tractable;
user-space services provide the mall-specific logic outside the kernel.

**Evidence in the demonstration.** Boot log shows each stage; a
deliberate-fault test demonstrates the panic handler.

## 10.3 Process management

**Implementation.** A process control block holds PID, address space,
state, credentials (uid, role, capability mask), open-file table and IPC
handles. The kernel provides spawn/exec of ELF64 programs from the
initrd or MallFS, exit, wait and kill, with the process states New,
Ready, Running, Blocked and Zombie. The first process, init, starts
authd, netd, syncd, logd and MallShell (and coreserverd, gatewayd on the
server).

**Role in MallOS.** Separate processes isolate the GUI from the network
client and the audit logger; a crash of one service can be detected and
restarted by init.

**Evidence in the demonstration.** Process list in System Diagnostics;
killing netd is shown to be survived by MallShell.

## 10.4 Thread management

**Implementation.** Kernel threads are used for internal work (deferred
interrupt work, idle, reaper). User threads share a process address
space and are created through a thread-create system call with their own
stacks, and thread-local state is saved on context switch.

**Role in MallOS.** netd uses separate receive and transmit threads;
MallShell separates input handling from rendering; the server uses
worker threads for client connections.

**Evidence in the demonstration.** Thread list per process; a demo shows
rendering continuing while network operations block.

## 10.5 CPU scheduling

**Implementation.** A preemptive multilevel feedback queue (MLFQ) driven
by a periodic timer interrupt. Levels: (0) interrupt-bottom-half and
alarm-handling threads, (1) interactive GUI and input, (2) normal
services such as sync and networking, (3) background work such as
reports and log compaction. Within a level, round-robin with a quantum
is used; threads that exhaust their quantum are demoted, and periodic
priority boosting prevents starvation. Scheduler statistics (context
switches, wait and run time) are recorded.

**Role in MallOS.** Alarms and user input must remain responsive while
background report generation is running.

**Evidence in the demonstration.** Diagnostics screen with queue
contents and a scripted workload that compares MLFQ behaviour with
simple FCFS and round-robin modes selectable at boot, for the lab
report.

## 10.6 Memory management

**Implementation.** A bitmap (or buddy) physical frame allocator
initialised from the Limine memory map; 4-level x86-64 paging using the
higher-half direct map; per-process address spaces with user/supervisor,
read/write and NX permissions; a kernel heap (kmalloc/kfree with free
lists); user heap growth through a system call; and a page-fault handler
that reports and terminates faulting processes. Demand paging and
copy-on-write are optional stretch features.

**Role in MallOS.** Isolation between MallShell, network and audit
services and protection of the kernel from faulty user code.

**Evidence in the demonstration.** A test program that dereferences an
invalid pointer is shown to be terminated while the system stays alive;
memory statistics are shown in Diagnostics.

## 10.7 Interrupt handling

**Implementation.** Interrupt Descriptor Table with exception handlers,
an interrupt controller (LAPIC and IOAPIC using ACPI MADT data), timer
interrupt for scheduling, keyboard and mouse interrupts, and NIC
interrupts. Handlers follow a top-half/bottom-half pattern: the top half
acknowledges the device and queues work, and a kernel thread completes
the processing. A polling fall-back for the NIC is kept in case of
interrupt-routing issues in virtual machines.

**Role in MallOS.** Prompt input response and reliable packet reception.

**Evidence in the demonstration.** Interrupt counters per vector in
Diagnostics; the log shows top-half and bottom-half timing.

## 10.8 Device and I/O management

**Implementation.** A common driver interface (probe, init, interrupt
handler, read, write, control), PCI enumeration, drivers for virtio-net,
virtio-blk, linear framebuffer, PS/2 keyboard and mouse, serial port and
real-time clock, and a device-node namespace. A block cache with
read-ahead and write-back reduces disk I/O.

**Role in MallOS.** Provides the hardware paths the mall software
requires: display, input, storage and network.

**Evidence in the demonstration.** Device list and driver statistics in
Diagnostics; disk throughput self-test.

## 10.9 File system

**Implementation.** A virtual file system (VFS) layer with two back
ends: a read-only USTAR-format initial RAM disk for boot assets (fonts,
icons, programs, default configuration) and **MallFS**, a simple
inode-based read/write file system with a block bitmap, directories,
permissions and a write-ahead log for crash consistency. MallDB and the
audit log are stored on MallFS.

**Role in MallOS.** Persistent, structured storage for configuration,
shop and inventory data, readings and audit records.

**Evidence in the demonstration.** Reboot test: data persists; a
power-loss simulation by killing the VM shows log-based recovery.

## 10.10 Networking

**Implementation.** A virtio-net driver feeds the lwIP TCP/IP stack (a
small, permissively licensed embedded stack) through a MallOS network
interface layer. The group implements the driver, packet buffers,
timers, deferred receive path and the socket system calls. A user-space
TLS library (BearSSL is the preferred candidate) runs
mutual-authenticated TLS over the socket API, and MallProto runs inside
TLS. Entropy for cryptography comes from CPU random-number instructions
and interrupt-timing jitter.

**Role in MallOS.** Workstation-server communication, server-device
communication, heartbeat and resynchronisation.

**Evidence in the demonstration.** Packet capture on the virtual LAN
shows encrypted traffic; a node with no valid certificate is refused.

## 10.11 Inter-process communication

**Implementation.** Pipes for streams, named message queues for
structured messages, shared-memory regions for large buffers (for
example camera frames), and notification flags. A local
publish/subscribe **event bus** between netd, MallShell and logd is
built on message queues.

**Role in MallOS.** netd delivers server events to MallShell; MallShell
passes commands to netd; privileged events are sent to logd.

**Evidence in the demonstration.** IPC statistics in Diagnostics; a test
harness measures message latency and throughput.

## 10.12 Synchronisation

**Implementation.** Interrupt-safe spinlocks, sleeping mutexes, counting
semaphores, condition variables and reader-writer locks. A lock-order
convention and a debug mode that detects order violations help prevent
deadlock. The classic problems appear as real components: the event
queue is a bounded producer-consumer buffer; the device registry is a
readers-writers problem; and per-client handler threads on the server
use a thread pool.

**Role in MallOS.** Correctness under concurrent updates from many
devices and workstations.

**Evidence in the demonstration.** Stress tests with deliberate race
conditions fail without locks and pass with them; the results are
included in the report.

## 10.13 User permissions and protection

**Implementation.** Hardware protection (ring 0 versus ring 3, NX bit,
supervisor-mode protections where available), per-process address
spaces, and software protection: every process carries a uid, role and
capability mask; system calls verify capabilities; files carry owner and
permission bits; and privileged operations create audit records.
Application-level role-based access control on the server builds on this
foundation.

**Role in MallOS.** Prevents a compromised or faulty service, or a
tenant account, from reaching data or commands outside its role.

**Evidence in the demonstration.** Permission-denied demonstrations for
each role and a negative test in which a user process attempts a
privileged system call.

# 11 Tools and Technologies

The stack is chosen for realism: every component must be implementable
and testable by a student group within one semester, on Windows
development machines, and must be well documented. Items that are heavy
to port are given a fall-back.

**Table 11.1 Technology evaluation and selection**

<table style="width:100%;">
<colgroup>
<col style="width: 0%" />
<col style="width: 14%" />
<col style="width: 28%" />
<col style="width: 18%" />
<col style="width: 37%" />
</colgroup>
<thead>
<tr class="header">
<th colspan="2"><strong>Area</strong></th>
<th><strong>Selected</strong></th>
<th><strong>Alternatives considered</strong></th>
<th><strong>Justification</strong></th>
</tr>
</thead>
<tbody>
<tr class="odd">
<td colspan="2"><strong>Kernel language</strong></td>
<td>C (freestanding), x86-64 assembly</td>
<td>C++, Rust</td>
<td>C and assembly have the largest body of OS-development material and
minimal runtime requirements. C++ and Rust need more runtime support or
a different toolchain.</td>
</tr>
<tr class="even">
<td colspan="2"><strong>Bootloader</strong></td>
<td>Limine (UEFI)</td>
<td>Custom bootloader, GRUB, legacy BIOS</td>
<td>Limine provides a documented protocol that gives the memory map,
framebuffer and modules, so time is spent on the kernel. Writing a
bootloader is explained in the report but not required.</td>
</tr>
<tr class="odd">
<td colspan="2"><strong>Architecture</strong></td>
<td>x86-64</td>
<td>ARM64, RISC-V, 32-bit x86</td>
<td>Matches QEMU, the lab PCs and the likely physical hardware.</td>
</tr>
<tr class="even">
<td colspan="2"><strong>Toolchain</strong></td>
<td>GCC or Clang cross-compiler for x86_64-elf, NASM, GNU Make, GDB</td>
<td>Native compiler</td>
<td>A cross-compiler prevents host headers and libraries leaking into
the kernel.</td>
</tr>
<tr class="odd">
<td colspan="2"><strong>Development host</strong></td>
<td>Windows with WSL2 (Ubuntu), VS Code, Git/GitHub</td>
<td>Native Linux</td>
<td>Matches the group's environment; the toolchain runs in WSL2.</td>
</tr>
<tr class="even">
<td colspan="2"><strong>Virtual machines</strong></td>
<td>QEMU with OVMF (UEFI) firmware</td>
<td>VirtualBox, VMware</td>
<td>Scriptable, supports serial output, a debugging stub, monitor
commands and screenshot capture. Multiple instances are launched by
scripts.</td>
</tr>
<tr class="odd">
<td colspan="2"><strong>Graphics</strong></td>
<td>Limine framebuffer, double-buffered software renderer,
bitmap/TrueType fonts (stb_truetype), PNG/JPEG decoding (stb_image)</td>
<td>VGA text, GPU drivers</td>
<td>The framebuffer works on any UEFI system with no GPU driver.</td>
</tr>
<tr class="even">
<td colspan="2"><strong>Input</strong></td>
<td>PS/2 keyboard and mouse with optional QEMU VMMouse absolute input</td>
<td>USB HID (xHCI)</td>
<td>PS/2 emulation is simple and available in QEMU. USB is a future
enhancement for physical hardware.</td>
</tr>
<tr class="odd">
<td colspan="2"><strong>Networking</strong></td>
<td>virtio-net driver + lwIP (NO_SYS mode)</td>
<td>Own TCP/IP stack, e1000 driver</td>
<td>virtio-net is simple and documented. lwIP reduces risk; e1000 is a
stretch goal for hardware.</td>
</tr>
<tr class="even">
<td colspan="2"><strong>Transport security</strong></td>
<td>TLS 1.2 with mutual authentication through BearSSL (fall-back:
Monocypher AEAD with pre-shared device keys)</td>
<td>OpenSSL, mbedTLS</td>
<td>BearSSL is small, needs no dynamic allocation and has
client-certificate support. The fall-back, clearly labelled as
prototype-grade, keeps the project unblocked.</td>
</tr>
<tr class="odd">
<td colspan="2"><strong>Password hashing</strong></td>
<td>Argon2id (Monocypher)</td>
<td>PBKDF2, bcrypt</td>
<td>Memory-hard and implemented in a compact public-domain library.</td>
</tr>
<tr class="even">
<td colspan="2"><strong>Storage and database</strong></td>
<td>MallFS + MallDB (small in-house typed record store with log)</td>
<td>SQLite port</td>
<td>SQLite needs a libc layer and custom VFS, so it is a stretch goal.
Table schemas are designed so a future SQLite migration is
straightforward.</td>
</tr>
<tr class="odd">
<td colspan="2"><strong>Device protocols</strong></td>
<td>Modbus TCP (implemented); camera frame stream (MJPEG/UDP);
KNXnet/IP, DALI via gateway, ONVIF/RTSP, SIP/RTP (design and adapter
interface)</td>
<td>BACnet/IP, OPC UA</td>
<td>Modbus TCP is simple enough to implement fully. Others are
documented as adapters and simulated.</td>
</tr>
<tr class="even">
<td colspan="2"><strong>Simulators</strong></td>
<td>Python (host side): Modbus meter, door, lighting, PA and camera
simulators with fault injection</td>
<td>Real hardware</td>
<td>No real equipment is needed and failure scenarios are
repeatable.</td>
</tr>
<tr class="odd">
<td colspan="2"><strong>Testing and CI</strong></td>
<td>QEMU headless smoke tests, host-built unit tests, GitHub
Actions</td>
<td>Manual only</td>
<td>Automated regression catches kernel breakage early.</td>
</tr>
<tr class="even">
<td colspan="5"><p><strong>Note on dependencies</strong></p>
<p>Third-party libraries (lwIP, BearSSL, Monocypher, stb) are used for
non-core functionality only. The kernel itself, including memory
management, scheduler, drivers, VFS/MallFS, IPC, synchronisation and the
GUI toolkit, is written by the group. All third-party code is listed
with its licence in the final report.</p></td>
</tr>
</tbody>
</table>

# 12 GUI Design

## 12.1 Design direction

The interface follows a modern enterprise control-room style: dark navy
surfaces, teal and blue accents, consistent spacing, clear typography
and unambiguous status colours. The aim is a commercial
building-management look rather than a student dashboard. The GUI runs
entirely inside MallOS: a user-space process (MallShell) renders into a
back buffer using the MallUI toolkit and copies dirty regions to the
framebuffer.

<img src="media/image5.png" title="gui.png"
style="width:5.625in;height:3.35417in" alt="gui.png" />

*Figure 12.1 Conceptual mock-up of the Command Center (design concept,
not an implemented screen)*

## 12.2 Visual style

**Table 12.1 Design tokens**

| **Token**                               | **Value**                                                          | **Use**                                                                             |
|-----------------------------------------|--------------------------------------------------------------------|-------------------------------------------------------------------------------------|
| **Background**                          | \#0B1220                                                           | Main canvas                                                                         |
| **Panel / Card**                        | \#111A2B / \#162238                                                | Navigation rail, top bar, cards                                                     |
| **Border**                              | \#22324D                                                           | Card outlines, separators                                                           |
| **Primary accent (teal)**               | \#14B8A6                                                           | Selected item, primary buttons, charts                                              |
| **Secondary accent (blue)**             | \#3B82F6                                                           | Information, lighting zones, links                                                  |
| **Text / muted text**                   | \#E6EDF7 / \#8FA3BF                                                | Body and secondary text                                                             |
| **Status: online / warning / critical** | \#22C55E / \#F59E0B / \#EF4444                                     | Health and alert indicators (always paired with an icon or label, not colour alone) |
| **Status: offline / stale**             | \#64748B / hollow marker with age                                  | Unreachable or late devices                                                         |
| **Typography**                          | Inter or Noto Sans (open-licence fonts) rendered with stb_truetype | Clear, readable sizes at 1280x720 and above                                         |

## 12.3 Layout and navigation

- **Top bar:** mall name, current screen, network status, alert counter,
  logged-in user and role, clock.

- **Left navigation rail:** Overview, Security, CCTV, Doors, Energy,
  Lighting, PA Zones, Shops, Inventory, Incidents, Reports, Settings.
  Items not permitted for the current role are hidden.

- **Main area:** cards, charts and the interactive floor map. Clicking a
  zone filters device and shop lists.

- **Alert drawer:** slides in from the right with active incidents and
  alerts, acknowledgement controls and links to the affected map
  location.

- **Confirmation dialogs:** all privileged commands require a clearly
  worded confirmation; the highest-impact actions require password
  re-entry.

## 12.4 Role-based visibility and permissions

**Table 12.2 Permission matrix (V = view, C = command or edit, O = own
data only, - = no access)**

| **Module**                       | **System Admin**    | **Mall Manager**  | **Security Operator** | **Facilities Operator** | **Tenant / Shop**            |
|----------------------------------|---------------------|-------------------|-----------------------|-------------------------|------------------------------|
| **Overview**                     | V                   | V                 | V (security focus)    | V (facility focus)      | Own shop status              |
| **CCTV / footage**               | V, export (audited) | V                 | V, export (audited)   | \-                      | \-                           |
| **Doors**                        | V, C                | V                 | V, C (non-protected)  | V                       | \-                           |
| **Energy**                       | V, reports          | V, reports        | \-                    | V, reports              | O (own meter if provided)    |
| **Lighting**                     | V, C                | V                 | \-                    | V, C                    | \-                           |
| **PA Zones**                     | V, C                | V, C              | V, C                  | V                       | \-                           |
| **Shops**                        | V, C                | V, C              | V                     | V                       | O (view/edit contact fields) |
| **Inventory**                    | V (if authorised)   | V (if authorised) | \-                    | \-                      | O, V and C                   |
| **Incidents**                    | V, C                | V, C              | V, C                  | V (facility incidents)  | \-                           |
| **Reports**                      | V                   | V                 | V (security)          | V (energy, facility)    | O                            |
| **Users / workstations / audit** | V, C                | V (limited)       | \-                    | \-                      | \-                           |
| **Settings / Diagnostics**       | V, C                | \-                | \-                    | \-                      | \-                           |

# 13 Functional Requirements

Priorities follow the MoSCoW method: **Must** requirements form the
minimum viable demonstration (Section 20); **Should** requirements are
planned if the schedule allows.

**Table 13.1 Functional requirements**

| **ID** | **Area**               | **Requirement**                                                                                                                                         | **Priority** |
|--------|------------------------|---------------------------------------------------------------------------------------------------------------------------------------------------------|--------------|
| FR-01  | Boot                   | Each node shall boot from a MallOS image directly to a login screen with no host operating system.                                                      | Must         |
| FR-02  | Auth                   | The system shall authenticate each workstation and each user before showing any data.                                                                   | Must         |
| FR-03  | RBAC                   | The system shall enforce the five roles and the permission matrix, with the server authoritative.                                                       | Must         |
| FR-04  | Command Center         | The system shall show mall status, connected workstations, camera/door/power/lighting summaries, incidents, alerts and device health.                   | Must         |
| FR-05  | Floor map              | The system shall display floor plans; selecting a floor or zone shall list its devices and shops.                                                       | Must         |
| FR-06  | CCTV                   | The system shall list cameras by floor and location with online/offline status, show at least one live (simulated) feed, and raise a signal-loss alert. | Must         |
| FR-07  | CCTV audit             | The system shall log footage views and exports with user, time and camera.                                                                              | Must         |
| FR-08  | Incidents              | The system shall record incidents with time stamps, links to cameras and doors, and history.                                                            | Must         |
| FR-09  | Doors                  | The system shall show open/closed and locked/unlocked state, forced-open reports and controller-offline status, and keep an action history.             | Must         |
| FR-10  | Door commands          | The system shall allow authorised users to lock/unlock non-protected doors after confirmation.                                                          | Should       |
| FR-11  | Protected devices      | The system shall refuse any command to a device marked protected (emergency exits, fire-safety).                                                        | Must         |
| FR-12  | Energy                 | The system shall show real-time power, floor and zone consumption, history charts and abnormal-consumption alerts.                                      | Must         |
| FR-13  | Energy reports         | The system shall generate daily and monthly energy summaries.                                                                                           | Should       |
| FR-14  | Lighting               | The system shall show lighting groups and allow authorised on/off and (where supported) dimming commands, with logs.                                    | Must         |
| FR-15  | Lighting schedules     | The system shall support scheduled lighting profiles.                                                                                                   | Should       |
| FR-16  | PA                     | The system shall show PA zones, allow zone selection, send authorised announcements to the test endpoint and keep history.                              | Must         |
| FR-17  | Shops                  | The system shall store, search, filter and map shop and tenant records.                                                                                 | Must         |
| FR-18  | Inventory              | The system shall provide product catalogue, stock update, search and low-stock alerts, restricted to the shop's own data.                               | Must         |
| FR-19  | Workstation management | The system shall register workstations, assign roles, show availability and detect disconnection.                                                       | Must         |
| FR-20  | Resync                 | A reconnecting workstation shall receive events it missed during the outage.                                                                            | Must         |
| FR-21  | Freshness              | The system shall display online, stale, offline and fault states for devices and workstations.                                                          | Must         |
| FR-22  | Audit                  | The system shall log privileged actions in an append-only, hash-chained audit log viewable by administrators.                                           | Must         |
| FR-23  | Diagnostics            | The system shall provide a diagnostics screen showing processes, threads, scheduler, memory, devices and network statistics.                            | Must         |
| FR-24  | Sessions               | The system shall time out idle sessions and support logout.                                                                                             | Should       |

# 14 Non-Functional Requirements

The values below are **design targets** to be measured during testing,
not results that have been achieved.

**Table 14.1 Non-functional requirements and targets**

| **ID**     | **Category**    | **Requirement / target**                                                                                                                              |
|------------|-----------------|-------------------------------------------------------------------------------------------------------------------------------------------------------|
| **NFR-01** | Performance     | Boot to login screen within about 30 seconds in QEMU; dashboard updates at an interactive frame rate; local input response without perceptible delay. |
| **NFR-02** | Latency         | An event published at the server reaches all connected workstations within about 2 seconds on the virtual LAN.                                        |
| **NFR-03** | Reliability     | A node failure or disconnect does not crash other nodes; one-hour soak test with no kernel panic.                                                     |
| **NFR-04** | Fault detection | Device or workstation loss is shown as stale/offline within three reporting intervals.                                                                |
| **NFR-05** | Security        | All workstation-server traffic is encrypted and mutually authenticated; passwords are never stored in plain text; privileged actions are audited.     |
| **NFR-06** | Safety          | No MallOS command path to life-safety systems exists.                                                                                                 |
| **NFR-07** | Usability       | Primary tasks reachable within three interactions from the Overview; consistent layout; status never conveyed by colour alone.                        |
| **NFR-08** | Scalability     | Demonstration with at least four workstations and 50 or more simulated devices; architecture designed for more.                                       |
| **NFR-09** | Maintainability | Modular code, coding standard, code review for every merge, documented interfaces for adapters and system calls.                                      |
| **NFR-10** | Portability     | Runs in QEMU/UEFI; other hypervisors and physical hardware are secondary and depend on supported drivers.                                             |
| **NFR-11** | Observability   | Serial log, kernel log levels, and diagnostics counters for every major subsystem.                                                                    |
| **NFR-12** | Data integrity  | MallFS recovers to a consistent state after an abrupt VM termination.                                                                                 |

# 15 Security and Safety Considerations

## 15.1 Security architecture

- **Workstation authentication:** each workstation holds a device key
  and certificate issued at enrolment; the server accepts only enrolled
  devices, and workstations pin the server certificate.

- **User authentication:** username and password verified by the server
  using Argon2id hashes; failed-attempt throttling; session tokens bound
  to the TLS session; idle timeout. The [development provisioning
  workflow](NETWORK.md#development-passwords) keeps shared demonstration
  passwords local and updates sealed accounts through audited changes.

- **Encrypted communication:** TLS 1.2 (mutual authentication) between
  workstations and server. The fall-back prototype channel uses
  authenticated encryption with per-session keys and replay counters and
  is documented as not production-grade.

- **Least privilege:** role-based permissions on the server; kernel
  capability masks for processes; per-shop data scoping derived from the
  authenticated identity.

- **Audit:** append-only log with a hash chain so tampering is
  detectable; privileged commands, footage exports, login events and
  administrative changes are recorded.

- **Privileged-action confirmation:** destructive or high-impact
  commands require explicit confirmation, and the most sensitive require
  password re-entry.

- **Network segmentation:** workstations cannot reach the device LAN.

- **Reduced attack surface:** the workstation image contains no shell,
  compiler, browser or package manager; only signed-off MallOS binaries
  are in the image.

## 15.2 Threat summary

**Table 15.1 Threats and mitigations**

| **Threat**                                   | **Mitigation**                                                                        |
|----------------------------------------------|---------------------------------------------------------------------------------------|
| **Rogue computer joins the network**         | Mutual TLS with enrolled device certificates; unknown devices are rejected and logged |
| **Eavesdropping or modification on the LAN** | Encrypted, integrity-protected transport                                              |
| **Stolen or guessed credentials**            | Memory-hard password hashing, throttling, session timeout, audit trail                |
| **Insider misuse of footage or commands**    | Role-based access, confirmation, audit log of access and exports                      |
| **Tenant reads another shop's inventory**    | Server-side scope derived from identity; negative tests                               |
| **Compromised workstation service**          | Process isolation, capability masks, no direct device-LAN access                      |
| **Replay of commands**                       | Sequence numbers, per-session keys, command timestamps                                |
| **Log tampering**                            | Hash-chained audit records; copies at the server only                                 |
| **Stale data causes a wrong decision**       | Explicit freshness states and age display                                             |
| **Malformed network input crashes a node**   | Strict parsers with length checks; fuzz testing on the host build                     |

## 15.3 Safety considerations

<table>
<colgroup>
<col style="width: 100%" />
</colgroup>
<thead>
<tr class="header">
<th><p><strong>Life-safety rule</strong></p>
<p>MallOS <strong>must never</strong> bypass, disable or override
emergency exits, fire-alarm panels, emergency lighting circuits or
voice-evacuation systems.</p>
<p>Such devices are registered as protected: they may be monitored
read-only where an interface exists, and the server rejects every
command to them. Door-release hardware must remain fail-safe by
electrical design, independent of MallOS availability.</p>
<p>If MallOS fails, building safety systems must continue to operate
unchanged.</p></th>
</tr>
</thead>
<tbody>
</tbody>
</table>

Additional rules: no testing against real mall infrastructure without
written authorisation from the owner; development and demonstration use
isolated simulators and virtual networks only; camera footage used in
testing must be synthetic or owned by the group; and any future
deployment must comply with applicable local regulations on
surveillance, privacy and data protection.

# 16 Development Methodology

The group will use an **iterative and incremental** approach with
two-week sprints, organised around a \*walking skeleton\*: a thin
end-to-end system (boot, framebuffer, login, one server message) built
as early as possible and then deepened. OS development carries high
integration risk, so working vertical slices are preferred to finishing
subsystems in isolation.

- **Version control:** Git with a GitHub repository; protected main
  branch; feature branches; pull requests reviewed by at least one other
  member.

- **Build system:** one top-level Makefile that builds the kernel, user
  programs, initrd and bootable image, and a script that launches the
  server and N workstation VMs.

- **Continuous integration:** GitHub Actions builds the image and runs a
  headless QEMU smoke test on every push.

- **Definition of done:** code merged, documented interface, test or
  demonstration script, no new warnings, and a short entry in the
  project log.

- **Debugging approach:** serial logging first; GDB through the QEMU
  debug stub; assertions; QEMU monitor for inspecting state.

- **Documentation:** each member keeps design notes for their subsystem,
  used to write the final report.

## 16.1 Scope tiers

To protect the schedule, features are divided into tiers. Only Tier 1 is
committed; Tiers 2 and 3 are pursued in order if time remains.

| **Tier**                    | **Content**                                                                                                                                                                                                                                                                                                                         |
|-----------------------------|-------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------|
| **Tier 1: Committed (MVD)** | Boot, kernel core, user-mode processes, threads, MLFQ, memory management, sync and IPC, PS/2 input, framebuffer GUI, virtio-net + lwIP, authenticated encrypted channel, Core Server, five roles, Command Center with floor map, simulated security/door/power/lighting/PA modules, shops and inventory, multi-VM sync, diagnostics |
| **Tier 2: Planned**         | MallFS with write-ahead log and persistent database, Modbus TCP client against the simulator, lighting schedules, daily/monthly energy reports, TLS (if the fall-back channel was used first), incident workflow polish                                                                                                             |
| **Tier 3: Stretch**         | Boot on physical hardware, e1000 driver, SMP, SQLite port, KNXnet/IP adapter, demand paging, USB keyboard                                                                                                                                                                                                                           |

# 17 Testing and Evaluation

Testing combines host-side unit tests for portable logic (allocators,
scheduler logic, protocol codecs, RBAC), automated QEMU integration
tests driven by serial-console assertions, and scripted multi-VM
scenarios.

**Table 17.1 Test plan**

| **ID**   | **Area**             | **Method**                                             | **Pass criterion**                                                                     |
|----------|----------------------|--------------------------------------------------------|----------------------------------------------------------------------------------------|
| **T-01** | Boot                 | Headless QEMU, serial log match                        | Role-specific banner and login prompt reached in all boots                             |
| **T-02** | Memory               | Kernel self-test; user invalid-pointer program         | No leaks reported; faulting process is terminated and system survives                  |
| **T-03** | Scheduler            | Synthetic CPU-bound and interactive workloads          | Interactive thread latency stays within the target; no starvation after priority boost |
| **T-04** | Synchronisation      | Race-condition stress (unlocked vs locked)             | Locked version gives consistent results over repeated runs                             |
| **T-05** | File system          | Write, reboot, verify; abrupt VM kill                  | Data persists; file system consistent after recovery                                   |
| **T-06** | Network              | Two VMs, TCP echo, loss/latency injection              | Correct delivery; recovery from link down and up                                       |
| **T-07** | Security: auth       | Unenrolled node and wrong password                     | Rejected and logged                                                                    |
| **T-08** | Security: RBAC       | Matrix test per role and module                        | Every denied action is denied by the server, every allowed action works                |
| **T-09** | Tenant isolation     | Modified client requests another shop's data           | Server denies and logs                                                                 |
| **T-10** | Protected devices    | Command to emergency-exit device                       | Rejected at the server in every role                                                   |
| **T-11** | Device faults        | Simulator drops camera, meter, door controller         | Stale, then offline states, with alert                                                 |
| **T-12** | Resync               | Disconnect a workstation, generate events, reconnect   | All missed events appear in order                                                      |
| **T-13** | Protocol robustness  | Fuzz MallProto parser on host                          | No crashes or memory errors in the run                                                 |
| **T-14** | GUI                  | Screenshot comparison via QEMU monitor                 | No layout regressions on the main screens                                              |
| **T-15** | Soak and performance | One-hour multi-VM run, boot and frame-time measurement | No panic; results compared with NFR targets                                            |

Evaluation will report measured values (boot time, context-switch cost,
message latency, memory use, frame time) in the final report, including
results that miss targets, together with an explanation.

# 18 Group Work Distribution

The distribution below assumes five members. If the group is smaller,
work packages WP4 and WP5 can be merged with adjacent packages and Tier
2 items reduced. Names are placeholders.

**Table 18.1 Work packages**

<table>
<colgroup>
<col style="width: 17%" />
<col style="width: 27%" />
<col style="width: 54%" />
</colgroup>
<thead>
<tr class="header">
<th><strong>Member</strong></th>
<th><strong>Work package</strong></th>
<th><strong>Principal responsibilities</strong></th>
</tr>
</thead>
<tbody>
<tr class="odd">
<td><p>[Group Leader]</p>
<p>[Reg. ID]</p></td>
<td>WP1: Project lead, boot and integration</td>
<td>Repository, build system, CI, Limine configuration, kernel entry and
init, serial log, QEMU multi-VM scripts, integration, report
assembly</td>
</tr>
<tr class="even">
<td><p>[Member 2]</p>
<p>[Reg. ID]</p></td>
<td>WP2: Core kernel</td>
<td>Interrupts and exceptions, memory management, processes, threads,
MLFQ scheduler, system calls, ELF loader, synchronisation and IPC
primitives, diagnostics data</td>
</tr>
<tr class="odd">
<td><p>[Member 3]</p>
<p>[Reg. ID]</p></td>
<td>WP3: Drivers and storage</td>
<td>PCI, PS/2 keyboard and mouse, virtio-blk, block cache, VFS, initrd,
MallFS, MallDB</td>
</tr>
<tr class="even">
<td><p>[Member 4]</p>
<p>[Reg. ID]</p></td>
<td>WP4: Networking and security</td>
<td>virtio-net, lwIP integration, socket syscalls, TLS, MallProto,
authentication, RBAC, audit log, Core Server services</td>
</tr>
<tr class="odd">
<td><p>[Member 5]</p>
<p>[Reg. ID]</p></td>
<td>WP5: GUI, modules and simulators</td>
<td>Framebuffer renderer, MallUI toolkit, MallShell screens, floor map,
charts, Python device simulators, gateway adapters, shop and inventory
screens</td>
</tr>
</tbody>
</table>

**Cross-cutting duties:** every member writes tests and design notes for
their own package, reviews at least one other member's pull requests
each week, and takes part in the weekly integration session. A
responsibility matrix (R = responsible, A = accountable, C = consulted)
will be kept in the repository.

# 19 Project Timeline

The plan assumes a 16-week semester and will be adjusted to the actual
academic calendar.

<img src="media/image6.png" title="gantt.png"
style="width:6.25in;height:3.375in" alt="gantt.png" />

*Figure 19.1 Development timeline (W = week) with milestones M1 to M7*

**Table 19.1 Milestones**

| **Milestone**                     | **Week** | **Exit criterion**                                                                   |
|-----------------------------------|----------|--------------------------------------------------------------------------------------|
| **M1: First boot**                | 2        | Image boots in QEMU, prints to serial and framebuffer                                |
| **M2: Kernel core**               | 6        | Interrupts, memory, threads, scheduler and syscalls working; first user process runs |
| **M3: Userland and GUI**          | 8        | Keyboard/mouse, disk, initrd and a drawn MallShell login screen                      |
| **M4: Networked login**           | 10       | Workstation authenticates to the server and receives a first event                   |
| **M5: Vertical slice**            | 12       | Floor map, one device module end-to-end with simulator, two workstations             |
| **M6: Feature complete (Tier 1)** | 14       | All MVD modules, roles and resync working                                            |
| **M7: Final demonstration**       | 16       | Hardening, test report, documentation and rehearsed demo                             |

# 20 Expected Deliverables

## 20.1 Software and documentation

- Bootable MallOS image(s) (ISO or disk image) for server and
  workstation roles, with build and run scripts.

- Complete source code repository: kernel, user space, MallUI, gateway
  adapters, simulators, tests, CI configuration.

- Design documentation: architecture, system-call reference, MallProto
  specification, adapter interface, data model.

- User guide for each role; administrator guide for enrolment and
  configuration.

- Test report with measured results; security and safety review; list of
  third-party components and licences.

- Final report, presentation and a recorded demonstration.

## 20.2 Minimum viable demonstration (MVD)

The following is what the group commits to show. It is deliberately
limited to features that can be completed and demonstrated with
simulated devices.

| **\#** | **MVD item**                  | **What is shown**                                                                                |
|--------|-------------------------------|--------------------------------------------------------------------------------------------------|
| 1      | Bootable MallOS image         | Server and workstation boot from the same kernel to different roles                              |
| 2      | Own graphical environment     | MallShell on the framebuffer, keyboard and mouse driven, with dark theme                         |
| 3      | Multiple VMs                  | One Core Server VM plus at least three workstation VMs on a virtual LAN                          |
| 4      | Authentication and roles      | Login for the five roles; different dashboards and denied actions                                |
| 5      | Network communication         | Encrypted workstation-server channel; unenrolled node refused                                    |
| 6      | Floor map and Command Center  | Map with zones; selecting a zone lists devices and shops                                         |
| 7      | Security monitoring and doors | Simulated camera feed, signal-loss alert, door state, forced-open alert, incident record         |
| 8      | Power monitoring              | Live and historical readings, abnormal-consumption alert                                         |
| 9      | Lighting and PA               | Zone commands with logs; PA announcement to the test endpoint                                    |
| 10     | Shops and inventory           | Directory, search, per-shop private inventory and low-stock alert                                |
| 11     | Resilience                    | Disconnect and reconnect of a workstation; stale/offline states and resync                       |
| 12     | OS concepts                   | Diagnostics: processes, threads, scheduler queues, memory, interrupts, IPC and sync stress tests |

# 21 Technical Limitations and Risks

## 21.1 Known limitations

- The prototype uses **simulated** devices. No compatibility with any
  particular commercial camera, controller, meter, lighting system or PA
  product is claimed, and no hardware integration has been tested.

- Live video is limited to simple frame streams; decoding H.264/H.265 or
  implementing full RTSP/ONVIF client stacks inside MallOS is out of
  scope.

- Single-core operation with PS/2 input and optional QEMU VMMouse
  integration. Power management, wireless networking and GPU acceleration
  are out of scope. Physical-hardware boot is best effort.

- The security design has not been independently audited. A custom OS
  has a far smaller track record than mature operating systems and is
  not suitable for production deployment without extensive review.

- Audio output of PA announcements is simulated; no live voice paging.

## 21.2 Risk register

**Table 21.1 Principal risks**

| **ID** | **Risk**                                              | **Likelihood / impact** | **Mitigation and fall-back**                                                                                             |
|--------|-------------------------------------------------------|-------------------------|--------------------------------------------------------------------------------------------------------------------------|
| **R1** | Kernel debugging consumes more time than planned      | High / High             | Early walking skeleton, serial logging, GDB, strict Tier system; start with simplest options                             |
| **R2** | Interrupt routing or virtio issues in QEMU on Windows | Medium / High           | Polling-mode fall-back for NIC and disk; test early under both TCG and accelerated modes                                 |
| **R3** | TLS library porting delays                            | Medium / Medium         | Use authenticated-encryption fall-back channel (clearly labelled) and upgrade later                                      |
| **R4** | Multi-VM networking on Windows hosts is awkward       | Medium / High           | Week-1 spike comparing QEMU socket networking, TAP bridge in WSL2, or running all VMs in WSL2; choose the one that works |
| **R5** | MallOS-hosted server too ambitious                    | Medium / High           | Reduce MallDB to fixed tables; as a last resort, run a reference server on the host and state this openly in the report  |
| **R6** | GUI performance with software rendering               | Medium / Medium         | Dirty-rectangle updates, low resolution option, cached text rendering                                                    |
| **R7** | Team member unavailable                               | Medium / Medium         | Pair-ownership of each package, documented interfaces, weekly integration                                                |
| **R8** | Scope creep                                           | High / Medium           | Tiered scope; changes need group approval and a schedule review                                                          |

# 22 Future Enhancements

- Symmetric multiprocessing, USB (xHCI) keyboard and mouse, and drivers
  for common physical NICs and storage controllers.

- Boot on selected physical hardware and measured or secure boot with
  signed images.

- A windowing system with a compositor and multiple applications per
  workstation.

- Porting SQLite, and replication to a standby server for high
  availability.

- Real integrations: Modbus TCP meters from specific vendors, KNXnet/IP
  and DALI gateways, ONVIF discovery and transcoding for RTSP cameras,
  SIP/RTP paging, BACnet/IP and OPC UA.

- Read-only monitoring of fire-alarm panel status through a certified
  interface, under qualified engineers' supervision.

- Analytics: anomaly detection in power data, occupancy estimation and
  predictive maintenance.

- Tenant self-service, point-of-sale integration, localisation
  (including Urdu with correct text shaping) and accessibility features.

- Independent security review and penetration testing before any real
  deployment.

# 23 GitHub Reference Projects and Standards

These projects are study references for design and technique. Licence
terms must be checked before any code is reused, and the group will
write its own kernel code and cite every reused component. Licences
below are indicated where well known; the repositories should be
re-verified at the start of the project.

**Table 23.1 Reference projects**

| **Project (GitHub)**                    | **Relevance to MallOS**                                                                         | **Licence (verify)** |
|-----------------------------------------|-------------------------------------------------------------------------------------------------|----------------------|
| **limine-bootloader/limine**            | Bootloader and boot protocol used by MallOS                                                     | BSD-2-Clause         |
| **limine-bootloader/limine-c-template** | Starting layout for a Limine-booted C kernel                                                    | See repository       |
| **SerenityOS/serenity**                 | Complete OS with GUI, networking and a modern design; study of architecture                     | BSD-2-Clause         |
| **klange/toaruos**                      | Hobby OS with compositing GUI, instructive for graphics and windowing                           | NCSA                 |
| **redox-os/redox**                      | Microkernel OS design and driver model (Rust)                                                   | MIT                  |
| **mit-pdos/xv6-public**                 | Teaching kernel: processes, scheduling, file system log; reference for MallFS and the scheduler | MIT                  |
| **dreamos82/Osdev-Notes**               | Community notes on OS development topics                                                        | See repository       |
| **lwip-tcpip/lwip**                     | Embedded TCP/IP stack used for networking                                                       | BSD-style            |
| **LoupVaillant/Monocypher**             | Compact cryptography: Argon2, AEAD                                                              | CC0 / BSD-2          |
| **nothings/stb**                        | Single-file image and TrueType libraries                                                        | Public domain / MIT  |
| **stephane/libmodbus**                  | Reference implementation of Modbus for study                                                    | LGPL                 |
| **pymodbus-dev/pymodbus**               | Modbus meter simulator on the host                                                              | BSD                  |
| **XKNX/xknx**                           | KNX/IP library, useful for testing KNX gateways                                                 | MIT                  |
| **bluenviron/mediamtx**                 | RTSP server for creating test camera streams and transcoding experiments                        | MIT                  |

BearSSL is published at bearssl.org (MIT licence).

**Table 23.2 Standards and specifications**

| **Topic**                             | **Specification**                                                                                                                      |
|---------------------------------------|----------------------------------------------------------------------------------------------------------------------------------------|
| **x86-64 architecture**               | Intel 64 and IA-32 Architectures Software Developer's Manual; AMD64 Architecture Programmer's Manual                                   |
| **Firmware and hardware**             | UEFI specification; ACPI specification; PCI Express base specification                                                                 |
| **Boot**                              | Limine boot protocol (Limine repository documentation)                                                                                 |
| **Virtual I/O**                       | OASIS VIRTIO specification (virtio-net, virtio-blk)                                                                                    |
| **Transport security**                | TLS 1.2 (RFC 5246)                                                                                                                     |
| **Cameras and streaming**             | RTSP (RFC 2326, RFC 7826); RTP (RFC 3550); ONVIF specifications (onvif.org)                                                            |
| **Voice paging**                      | SIP (RFC 3261)                                                                                                                         |
| **Industrial and building protocols** | Modbus Application Protocol and Modbus TCP specifications (modbus.org); KNX specifications incl. KNXnet/IP (knx.org); DALI (IEC 62386) |

# 24 Conclusion

MallOS proposes a bootable, networked, role-based operating system for
shopping-mall operations. It combines a substantial operating-system
engineering task (boot, kernel, scheduling, memory, drivers, file
system, networking, IPC, synchronisation and protection) with a coherent
application domain in which those concepts have a visible purpose. The
architecture separates workstations, a central server and a device
gateway layer, applies least privilege and audit logging, shows device
freshness honestly, and keeps life-safety systems strictly outside
MallOS's control.

The proposal is intentionally candid about scope. The committed
prototype uses simulated devices, a bounded set of drivers and a tiered
plan with defined fall-backs. This gives the group a realistic path to a
working demonstration with several virtual machines, while the gateway
design leaves room for real-hardware integration in the future. We
believe the project is both technically rigorous and achievable, and we
request approval to proceed.

**Approval**

| **Role**     | **Name**            | **Signature** | **Date** |
|--------------|---------------------|---------------|----------|
| Group Leader | \[NAME\]            |               | \[DATE\] |
| Instructor   | \[INSTRUCTOR NAME\] |               | \[DATE\] |

## M6 implementation notes for Tables 12.2 and 20.2

The original proposal above remains the design record. See the
[effective permission matrix](SECURITY.md#effective-m6-role-matrix)
for the five actual roles and [M6 acceptance report](M6_REPORT.md)
for the executed demonstration. The deployed plan has eight common
area meters and no per-shop submeter. Conditional management grants
to inventory are off. Only enrolled tenant sessions can access their
own unit. The tenant can browse public locations and change its own
contact. Stations retain their provisioned identity across restarts.
Facilities commands lighting and reads PA. Manager and Security can
announce. Only administrators can change user and station access.

Core is a dedicated service console at boot. The workstation role
presents the user login. Live synthetic camera views are audited.
M7 adds an audited export of a single synthetic still to the private Core disk. There is no video recording. History is bounded
on this teaching system. The longer reporting and reliability targets
are described in [operating limits](KNOWN_ISSUES.md).

## M7 scope audit

FR-01 through FR-24 use the M6 functional mapping in M6_REPORT.md,
supplemented by the M7 display, twin, FR-07 still export and FR-23
queue counts. Server images boot to a local aggregate service console.
Only workstation images boot to a user sign-in screen. A disk image
meets section 20.1. No ISO is necessary.

FR-13 is a Should. The ten-second ring covers about an hour. A UTC
day or month could span missing samples, shutdowns and overwritten
buckets. Persisting complete rollups needs additional replay and
retention design. The workstation therefore shows the sampled span
and marks gaps. CSV files would require an account-private storage
boundary on shared workstations. Keep reports on screen. Modbus and
sound playback remain outside this isolated simulation.

## M7.1 follow-up

Reproduce the five-user timeout on WSLg with issued-profile snapshots.
Preserve expiry, revocation, scoped events, the 2D plan and 3D controls.
Compare equivalent six-guest workloads and three graphics modes. Require
a separate 30-minute interactive run under normal policy, controlled
delay tests and fresh KVM and TCG regression and continuous hours.
Provide a Windows controller and WSL editor tasks for existing deployments,
plus an independently checked local archive without operator material.
See WINDOWS.md for the host boundary and M71_PERFORMANCE.md for the data.
