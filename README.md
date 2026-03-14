ESP32-C3 Fan Control with Captive Portal
Project Overview
This project implements a standalone Wi-Fi Access Point using an ESP32-C3 Super Mini to control a DC fan. It features a Captive Portal, which automatically redirects connected devices to a web-based control interface, eliminating the need for users to manually enter an IP address.

Technical Features
Captive Portal: Uses DNSServer to intercept all DNS requests and redirect them to the ESP32's local IP (192.168.4.1).

PWM Control: Utilizes the ESP32 ledc peripheral to manage fan speed with an 8-bit resolution (0-255).

Asynchronous Interaction: Employs JavaScript Fetch API to update fan state and speed without page refreshes.

Web Server: A built-in server handles HTTP GET requests for state changes and PWM duty cycle updates.

Hardware Configuration
Microcontroller: ESP32-C3 Super Mini

Control Pin: GPIO 3 (PWM Output)

PWM Frequency: 1000 Hz

PWM Resolution: 8-bit

Default IP Address: 192.168.4.1

Connectivity Details
SSID: ESP32-Fan-Control

Password: 12345678

DNS Port: 53

HTTP Port: 80

Software Architecture
Setup Phase: Initializes Serial communication, configures PWM via ledcAttachChannel, sets up the Soft Access Point, and starts the DNS and Web servers.

Loop Phase: Continuously processes DNS requests and client HTTP requests.

Route Handlers:

/: Serves the HTML/CSS/JS UI stored in program memory (PROGMEM).

/fan: Processes the 'state' parameter to toggle the motor.

/speed: Processes the 'value' parameter to adjust PWM duty cycle.

/generate_204, /fwlink, etc.: Handle OS-specific captive portal detection for Android, iOS, and Windows.
