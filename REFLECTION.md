# Lesson 8 Reflection: M5StickS3 + SoftAP + Sinric Pro Cloud Elements

## 1. Provisioning Economics & Customer Onboarding

SoftAP provisioning lowers the cost of every stage after the sale. With **pre-flashed credentials**, each unit must be programmed with the customer's Wi-Fi SSID and password before shipping. That creates a per-order manufacturing step, prevents generic inventory, and makes any router or password change a field-service call or a product return. Each of those raises Customer Acquisition Cost (CAC), because onboarding effort is part of the cost of winning and keeping a customer.

With SoftAP, one generic firmware image ships to every customer. In this project, a non-technical user held BtnA, joined the `M5StickS3-Setup` network, opened `192.168.4.1` and entered credentials in under a minute. No technician, laptop or proprietary app was needed. Field installation labour falls to almost zero, and a site can re-provision itself after a network change, which removes a major category of support tickets.

**BLE provisioning** gives a smoother experience on a phone, but it needs a companion mobile app. Building and maintaining that app on iOS and Android, getting it through app-store review, and handling Bluetooth permission problems all add development and support costs. SoftAP works from any browser on any device. Its trade-offs are that the phone temporarily loses internet ("No internet, stay connected?") and that it only works with 2.4 GHz networks, so a short quick-start card is still needed to keep tickets low. For low-volume or cost-sensitive B2B products, SoftAP gives the lowest total onboarding cost.

## 2. Security & Credential Lifecycle Management

Wi-Fi credentials and cloud API keys belong to **different owners and have different lifecycles**. The Wi-Fi password belongs to the customer's site and changes whenever their IT team rotates it. SoftAP stores it in the ESP32's NVS (non-volatile storage) partition, so it never appears in source code and can be reset locally with BtnA. The `APP_KEY` / `APP_SECRET` belong to the vendor's cloud account and authenticate the device to Sinric Pro, which uses them to sign every message with HMAC. Keeping the two separate means a customer's network change never needs a firmware rebuild, and a vendor key rotation never exposes customer networks.

This project's `main.cpp` hard-codes `APP_KEY` and `APP_SECRET`, which is acceptable for a lab but dangerous at scale. In a **B2B deployment of 10,000 units** sharing one compiled-in secret, extracting the flash from a single stolen device exposes the key for the whole fleet. An attacker could then:

- impersonate devices and send false state reports, breaking audits;
- send unauthorised commands, such as switching off displays across every site;
- exhaust API quotas or rate limits and cause a fleet-wide outage.

Rotating that key would mean reflashing all 10,000 units, which is a costly, SLA-breaching recall-style operation. Best practice is **per-device credentials** issued at manufacturing or first registration, ESP32-S3 **flash encryption and secure boot**, and **OTA-based key rotation**, so a breach affects one device rather than the whole customer base.

## 3. Bidirectional State & SLA Accountability

Cloud-to-device control is only half the system. If a technician presses BtnA and the device does not report it, the dashboard shows a "state drift": the cloud thinks the display is OFF while it is actually ON. Calling `sendPowerStateEvent()` and `sendToggleStateEvent()` on every local button press keeps the cloud record matching what the device is really doing.

This matters commercially in three ways:

- **SLAs:** uptime and response-time commitments can only be measured if the provider has accurate, timestamped state data. Each event and command response in this project carries a `createdAt` timestamp and a `success` flag, which together form an audit trail of who changed what and when.
- **Energy auditing:** energy reporting needs actual on-hours, not just commanded on-hours. Without edge reporting, local overrides would be invisible and energy-saving claims would be unverifiable.
- **Remote troubleshooting:** during testing, the serial logs showed that commands from `"clientId": "scheduler"` were switching the display OFF about a second after a manual `"clientId": "portal"` ON. Without bidirectional state and source tagging, this would have looked like a hardware fault and probably led to a site visit. With it, the cause (a conflicting schedule) was found remotely in minutes. That is the difference between a cheap support ticket and an expensive truck roll.

Bidirectional state turns a remote switch into an accountable, auditable service, which enterprise buyers need before signing an SLA.

## 4. Commercial Use-Case Adaptation

**Product: "ShelfSync", a smart shelf-edge and counter display controller for retail chains (B2B).**

**Target buyer:** operations and facilities managers at mid-sized retail and F&B chains, such as pharmacies, convenience stores and café chains with 20–500 outlets in Malaysia and the region.

**Value proposition:** head office can switch on or off, dim, and schedule in-store displays and promotional signage across every outlet from one cloud dashboard, with no IT staff on site.

- **SoftAP onboarding:** a store manager installs a unit in two minutes using the store's own Wi-Fi.
- **Cloud Elements:** Power, Toggle and Range (brightness) controls are set per store or per region, with schedules that dim signs after closing.
- **Edge reporting:** this provides a verified on-hours log for energy audits and ESG reporting.

The benefits are lower electricity costs, a consistent brand experience, and fewer staff hours spent managing displays manually.

**Pricing model: hybrid, with low hardware margin plus recurring SaaS** (illustrative figures):

- **Hardware:** about RM 150 per unit (bill of materials about RM 90, 30–40% margin), priced low to win deals.
- **SaaS subscription:** RM 10 per device per month, covering multi-site dashboard, scheduling, energy reports, user roles, SLA-backed uptime and OTA updates.

For a 200-outlet chain with 2 units per outlet, hardware earns a one-time ~RM 60,000, while the subscription earns ~RM 48,000 every year at high margin. Recurring revenue raises customer lifetime value (LTV), justifies a higher CAC, and creates switching costs, because schedules and audit history live in the platform.
