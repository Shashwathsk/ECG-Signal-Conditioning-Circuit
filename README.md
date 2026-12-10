# ECG Signal Acquisition and Processing System

An embedded biomedical signal acquisition system integrating analog signal conditioning, digital signal processing, and real-time ECG waveform visualization using the AD620 instrumentation amplifier, TL071 operational amplifiers, and ESP32-C3 microcontroller.

## 1. Project Overview

Electrocardiography (ECG) is a non-invasive technique used to record the electrical activity of the human heart. Due to their low amplitude, ECG signals are highly susceptible to power-line interference, baseline wander, muscle artefacts, and high-frequency noise.

This project presents the design, simulation, hardware implementation, and experimental evaluation of a single-lead ECG acquisition system combining analog and digital signal processing techniques.

The developed system incorporates a nominal analog bandwidth of 0.05–150 Hz, adjustable amplification, DC offset adjustment, continuous ADC acquisition, multiple digital filtering configurations, and an interactive HTML-based monitoring dashboard.

## 2. Key Features

- Single-lead ECG acquisition using Lead I configuration.
- Custom analog signal conditioning circuit.
- AD620-based differential signal amplification.
- Second-order Sallen–Key Butterworth active filters.
- Adjustable voltage gain and DC offset.
- ESP32-C3-based 12-bit SAR ADC acquisition.
- Nominal effective sampling frequency of 1000 Hz.
- ADC block averaging for noise reduction.
- Digital suppression of 50 Hz power-line interference and its harmonics.
- Multiple selectable digital filtering configurations.
- Real-time ECG waveform visualization and overlay comparison.
- Frequency-domain analysis using Fast Fourier Transform (FFT).
- Experimental heart-rate estimation using R-peak detection.
- ECG data export.
- Modular hardware and software architecture.

## 3. System Architecture

The system consists of three major functional sections:

### Analog Signal Conditioning

- ECG electrodes – Lead I configuration
- AD620 instrumentation amplifier
- Second-order high-pass filter (0.05 Hz)
- Second-order low-pass filter (150 Hz)
- Adjustable non-inverting amplifier
- DC offset adjustment circuit

### Digital Signal Acquisition and Processing

- ESP32-C3 microcontroller
- Continuous 12-bit SAR ADC acquisition
- ADC block averaging
- IIR comb filtering
- Digital low-pass and high-pass filtering
- Moving average filtering

### Real-Time Visualization

- USB serial communication
- HTML-based ECG monitoring dashboard
- Raw and filtered waveform comparison
- FFT spectrum analysis
- Experimental heart-rate estimation
- ECG data export

## 4. Technical Specifications

| Parameter | Specification |
|---|---|
| ECG configuration | Single-lead, Lead I |
| Instrumentation amplifier | AD620 |
| Operational amplifier | TL071 |
| Analog power supply | ±9 V dual battery supply |
| Analog high-pass filter | 0.05 Hz, second order |
| Analog low-pass filter | 150 Hz, second order |
| Analog filter topology | Sallen–Key Butterworth |
| Instrumentation amplifier measured gain | 7 |
| Additional adjustable gain | 11–111 |
| Microcontroller | ESP32-C3 |
| ADC architecture | SAR |
| ADC resolution | 12-bit |
| ADC input pin | GPIO 0 |
| ADC hardware sampling rate | Nominal 32 kHz |
| ADC block averaging | 32 samples |
| Effective sampling frequency | Nominal 1000 Hz |
| Serial baud rate | 921600 |
| Communication | USB Serial |
| Visualization | HTML-based dashboard |

## 5. Analog Circuit Design

### 5.1 Instrumentation Amplifier

The AD620 instrumentation amplifier amplifies weak differential ECG signals while rejecting common-mode interference.

An adjustable gain resistor allows the amplification to be calibrated according to the acquired signal amplitude.

### 5.2 High-Pass Filter

A second-order unity-gain Sallen–Key Butterworth high-pass filter attenuates DC components and slow baseline variations.

- Cut-off frequency: 0.05 Hz
- Resistors: 1.5 MΩ and 3 MΩ
- Capacitors: 1.5 µF each
- Quality factor: 0.707
- Roll-off magnitude: 40 dB/decade

### 5.3 Low-Pass Filter

A second-order unity-gain Sallen–Key Butterworth low-pass filter attenuates unwanted high-frequency noise.

- Cut-off frequency: 150 Hz
- Resistors: 7.5 kΩ each
- Capacitors: 100 nF and 200 nF
- Quality factor: 0.707
- Roll-off magnitude: 40 dB/decade

### 5.4 Adjustable Amplification and DC Offset

Two TL071-based amplifier stages provide adjustable signal amplitude and DC offset correction.

The first stage provides an adjustable theoretical voltage gain of 11–111, while the second stage shifts the signal voltage level for ESP32-C3 ADC compatibility.

## 6. Digital Signal Processing

Digital signal processing is implemented on the ESP32-C3 to improve ECG waveform clarity and reduce unwanted interference.

| Digital Filter | Configuration | Purpose |
|---|---|---|
| IIR Comb Filter | 50 Hz and its harmonics | Power-line interference suppression |
| Digital LPF | Eighth-order Butterworth, 150 Hz | High-frequency noise reduction |
| Digital HPF | Second order, 0.2 Hz | Baseline wander reduction |
| Moving Average Filter | 20-sample window | Waveform smoothing |

### Available Processing Modes

**Mode 1 – Raw ECG**

ADC block-averaged ECG signal without additional digital filtering.

**Mode 2 – Combined Digital Filtering**

IIR Comb Filter → Eighth-Order LPF → Second-Order HPF

**Mode 3 – Moving Average Filtering**

20-Sample Moving Average Filter → Second-Order HPF

All three processing paths operate in parallel, allowing real-time comparison of their respective outputs.

## 7. ECG Monitoring Dashboard

The HTML-based dashboard provides an interactive interface for real-time ECG monitoring and signal analysis.

### Dashboard Functionalities

- Live ECG waveform plotting.
- Selection of raw and digitally filtered signals.
- Multiple waveform overlay comparison.
- Frequency-domain visualization using FFT.
- Experimental heart-rate estimation in BPM.
- ECG data acquisition and export.
- Serial communication with the ESP32-C3.

The dashboard enables visual comparison of different filtering configurations and evaluation of their effects on ECG waveform quality.

## 8. Hardware and Software Requirements

### Hardware

- AD620 instrumentation amplifier
- TL071 operational amplifiers
- ESP32-C3 development board
- ECG electrodes and lead cables
- Resistors and capacitors
- Adjustable potentiometers
- Custom circuit boards
- ±9 V dual battery power supply

### Software and Development Tools

- Arduino IDE
- Embedded C/C++
- ESP32 Arduino Core
- ESP-IDF ADC continuous driver
- HTML, CSS and JavaScript
- OrCAD Capture CIS
- PSpice

### Testing Equipment

- Digital storage oscilloscope (DSO)
- Function generator
- Digital multimeter

## 9. Experimental Results

The individual analog circuit stages were evaluated through theoretical calculations, circuit simulations, and experimental measurements.

| Test Parameter | Result |
|---|---|
| Instrumentation amplifier input | 5 mV |
| Instrumentation amplifier output | 35 mV |
| Measured instrumentation amplifier gain | 7 |
| HPF output at 100 Hz | Approximately 5 mV |
| LPF output at 100 Hz | Approximately 4.57 mV |
| Nominal analog bandwidth | 0.05–150 Hz |
| Analog filter attenuation at cut-off | −3 dB |
| Analog filter roll-off magnitude | 40 dB/decade |

The implemented digital filtering configurations assisted in reducing power-line interference, baseline variations, and high-frequency noise.

The developed prototype successfully demonstrates analog signal conditioning, digital ECG acquisition, signal processing, and real-time waveform visualization.

## 10. Project Limitations

- Limited ADC resolution compared with dedicated biomedical acquisition systems.
- Residual power-line interference and motion artefacts.
- Potential ECG waveform distortion introduced by digital filtering.
- Absence of an active right-leg drive circuit.
- Further calibration and experimental validation are required.
- Lack of medical-grade electrical isolation and patient protection.

## 11. Future Scope

- Integration of a 16-bit or higher-resolution ADC.
- Implementation of an active right-leg drive circuit.
- Improved shielding, grounding, and noise suppression.
- Medical-grade electrical isolation and input protection.
- Wireless ECG monitoring using Wi-Fi or Bluetooth.
- Standalone monitoring using an OLED or LCD display.
- Long-term ECG recording and automated waveform analysis.
- Development of abnormal heartbeat detection algorithms.
- Improved preservation of diagnostically relevant ECG waveform characteristics.

## 12. Applications

- Biomedical instrumentation education.
- Analog and digital signal processing experiments.
- Embedded system development.
- Experimental ECG waveform analysis.
- Research and development of low-cost biomedical acquisition prototypes.

## 13. Project Team

| Name | Role |
|---|---|
| Shashwath S Kamatagi | Project Team Member |
| Vismay Y Gowda | Project Team Member |
| Yuktha Sai V Reddy | Project Team Member |

**Project Guide:** Dr. Keka Mukhopadhyay  
Assistant Professor, Department of Electronics and Communication Engineering

**Institution:** CMR Institute of Technology, Bengaluru

**University:** Visvesvaraya Technological University (VTU)

**Department:** Electronics and Communication Engineering

**Academic Project:** Third Semester B.E. Mini Project

## 14. Disclaimer

This project is developed exclusively for educational, experimental, and research purposes.

Although the analog circuit is designed around a nominal diagnostic ECG bandwidth of 0.05–150 Hz, the developed prototype is not a clinically validated or certified medical device.

Do not connect this prototype to a person without appropriate medical-grade electrical isolation, input protection, and patient safety validation. Battery operation alone does not guarantee electrical safety, particularly when connected to a computer or external testing equipment.

The system must not be used for medical diagnosis, treatment, or clinical decision-making.
