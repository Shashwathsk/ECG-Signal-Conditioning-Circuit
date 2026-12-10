    // ESP32-C3 ECG: three waveform outputs, in volts.
    #include <Arduino.h>
    #include <math.h>
    #include <string.h>
    #include "esp_adc/adc_continuous.h"
    #include "esp_adc/adc_cali.h"
    #include "esp_adc/adc_cali_scheme.h"
    #include "soc/soc_caps.h"
    #include "esp_err.h"

    #define ADC_GPIO 0
    #define ADC_SAMPLE_RATE 1000
    #define AVERAGE_SAMPLES 32
    #define ADC_HARDWARE_RATE (ADC_SAMPLE_RATE * AVERAGE_SAMPLES)
    #define ADC_BUFFER_SIZE 256
    #define QUEUE_SIZE 2048
    #define SERIAL_BAUD 921600
    #define DIAGNOSTIC_MODE 0 // 1: statistics in Serial Monitor; 0: waveform CSV
    #define ADC_ATTENUATION ADC_ATTEN_DB_12
    #define LOWPASS_FREQUENCY_HZ 150.0f
    #define HIGHPASS_FREQUENCY_HZ 0.2

    QueueHandle_t adcQueue = nullptr;
    adc_continuous_handle_t adcHandle = nullptr;
    adc_cali_handle_t calibrationHandle = nullptr;
    adc_unit_t adcUnit;
    adc_channel_t adcChannel;
    volatile uint32_t totalSamples = 0, droppedSamples = 0, adcReadErrors = 0;
    struct ADCData { uint16_t adcValue; uint32_t sequence; };

    void checkError(esp_err_t error, const char *message) {
        if (error == ESP_OK) return;
        while (true) {
            Serial.printf("%s: %s\n", message, esp_err_to_name(error));
            delay(1000);
        }
    }

    // Eighth-order Butterworth LPF (four second-order sections).
    struct LowPassSection {
        float b0, b1, b2, a1, a2, z1, z2;
        bool initialized;
        void reset() { z1 = z2 = 0.0f; initialized = false; }
        void begin(float q) {
            const float w = 2.0f * PI * LOWPASS_FREQUENCY_HZ / ADC_SAMPLE_RATE;
            const float c = cosf(w), alpha = sinf(w) / (2.0f * q);
            const float a0 = 1.0f + alpha;
            b0 = (1.0f - c) / (2.0f * a0);
            b1 = 2.0f * b0; b2 = b0;
            a1 = -2.0f * c / a0; a2 = (1.0f - alpha) / a0;
            reset();
        }
        float process(float x) {
            if (!initialized) {
                z1 = (1.0f - b0) * x; z2 = (b2 - a2) * x;
                initialized = true;
            }
            const float y = b0 * x + z1;
            z1 = b1 * x - a1 * y + z2;
            z2 = b2 * x - a2 * y;
            return y;
        }
    };
    LowPassSection combLP8Stages[4];
    void initializeCombLowPass8() {
        combLP8Stages[0].begin(0.5097955791f);
        combLP8Stages[1].begin(0.6013448869f);
        combLP8Stages[2].begin(0.8999762231f);
        combLP8Stages[3].begin(2.5629154477f);
    }
    void resetCombLowPass8() {
        for (auto &stage : combLP8Stages) stage.reset();
    }
    float combLowPass8(float x) {
        for (auto &stage : combLP8Stages) x = stage.process(x);
        return x;
    }



    // Second-order Butterworth HPF; double precision for the very low cutoff.
    struct HighPassSection {
        double b0, b1, b2, a1, a2, z1, z2, offset;
        bool initialized;
        void reset() { z1 = z2 = offset = 0.0; initialized = false; }
        void begin() {
            const double k = tan(3.14159265358979323846 * HIGHPASS_FREQUENCY_HZ / ADC_SAMPLE_RATE);
            const double norm = 1.0 / (1.0 + sqrt(2.0) * k + k*k);
            b0 = norm; b1 = -2.0 * norm; b2 = norm;
            a1 = 2.0 * (k*k - 1.0) * norm;
            a2 = (1.0 - sqrt(2.0)*k + k*k) * norm;
            reset();
        }
        float process(float input) {
            if (!initialized) { offset = input; initialized = true; }
            const double x = (double)input - offset;
            const double y = b0*x + z1;
            z1 = b1*x - a1*y + z2;
            z2 = b2*x - a2*y;
            return (float)y;
        }
    };
    HighPassSection combHPF, maHPF;

    // Independent 20-sample moving average.
    #define MOVING_AVERAGE_SAMPLES 20
    float maBuffer[MOVING_AVERAGE_SAMPLES] = {};
    float maSum = 0.0f;
    uint32_t maIndex = 0;
    uint32_t maCount = 0;

    void resetMovingAverage()
    {
        memset(maBuffer, 0, sizeof(maBuffer));
        maSum = 0.0f;
        maIndex = 0;
        maCount = 0;
    }

    float movingAverageFilter(float input)
    {
        maSum -= maBuffer[maIndex];
        maBuffer[maIndex] = input;
        maSum += input;
        maIndex = (maIndex + 1) % MOVING_AVERAGE_SAMPLES;
        if (maCount < MOVING_AVERAGE_SAMPLES) ++maCount;
        // During startup/reset, average only the available samples.
        return maSum / maCount;
    }
    // =====================================================
    // DC-PRESERVING IIR COMB (independent branch from Raw)
    // H(z) = G * (sum_{k=0}^{N-1} z^-k) * (1-a*z^-1)/(1-r*z^-N)
    // a = r^(1/N) cancels the real DC-adjacent pole; G normalizes DC gain.
    // =====================================================
    #define COMB_MAINS_HZ 50
    #define COMB_DELAY (ADC_SAMPLE_RATE / COMB_MAINS_HZ)
    #define COMB_R 0.60f
    static_assert(ADC_SAMPLE_RATE % COMB_MAINS_HZ == 0, "Comb requires integer delay");
    static_assert(COMB_R > 0.0f && COMB_R < 1.0f, "Comb feedback must be stable");
    float combX[COMB_DELAY], combY[COMB_DELAY];
    uint32_t combIndex = 0;
    double combSum = 0.0, combOneMinusA = 0.0, combGain = 0.0;
    bool combReady = false;
    void resetComb() { combReady = false; combIndex = 0; }
    void initializeComb() {
        combOneMinusA = -expm1(log((double)COMB_R) / COMB_DELAY);
        combGain = (1.0 - COMB_R) / (COMB_DELAY * combOneMinusA);
        resetComb();
    }
    float combFilter(float x) {
        if (!combReady) {
            for (uint32_t i = 0; i < COMB_DELAY; ++i) { combX[i] = x; combY[i] = x; }
            combSum = (double)x * COMB_DELAY;
            combReady = true;
            return x;
        }
        const double delta = (double)x - combX[combIndex];
        const float y = (float)(combGain * (delta + combOneMinusA * combSum)
                                + (double)COMB_R * combY[combIndex]);
        combSum += delta;
        combX[combIndex] = x;
        combY[combIndex] = y;
        combIndex = (combIndex + 1) % COMB_DELAY;
        return y;
    }

    // Continuous ADC acquisition, with sequence tracking for queue losses.
    void acquisitionTask(void *) {
        uint8_t buffer[ADC_BUFFER_SIZE];
        uint32_t bytesRead = 0;
        while (true) {
            esp_err_t result = adc_continuous_read(adcHandle, buffer, sizeof(buffer), &bytesRead, 1000);
            if (result == ESP_OK) {
                for (uint32_t i = 0; i + SOC_ADC_DIGI_RESULT_BYTES <= bytesRead; i += SOC_ADC_DIGI_RESULT_BYTES) {
                    adc_digi_output_data_t sample;
                    memcpy(&sample, buffer + i, sizeof(sample));
                    if (sample.type2.channel != adcChannel) continue;
                    ADCData data = {};
                    data.adcValue = sample.type2.data;
                    data.sequence = ++totalSamples;
                    if (xQueueSend(adcQueue, &data, 0) != pdTRUE) ++droppedSamples;
                }
            } else if (result != ESP_ERR_TIMEOUT) {
                ++adcReadErrors;
                vTaskDelay(1);
            }
        }
    }

    void resetFilters() {
        resetMovingAverage();
        resetComb();
        resetCombLowPass8();
        combHPF.reset();
        maHPF.reset();
    }

    void printingTask(void *) {
        ADCData data;
        uint32_t lastSequence = 0, count = 0, frames = 0, calibrationErrors = 0;
        uint32_t lastReport = millis(), lastTotal = 0;
        int32_t sumMv = 0;
        while (true) {
            if (xQueueReceive(adcQueue, &data, portMAX_DELAY) != pdTRUE) continue;
            if (lastSequence && data.sequence != lastSequence + 1) {
                sumMv = 0; count = 0; resetFilters();
            }
            lastSequence = data.sequence;
            int mv = 0;
            if (adc_cali_raw_to_voltage(calibrationHandle, data.adcValue, &mv) != ESP_OK) {
                ++calibrationErrors;
                sumMv = 0; count = 0; resetFilters();
                continue;
            }
            sumMv += mv;
            if (++count < AVERAGE_SAMPLES) continue;
            const float raw = sumMv / (1000.0f * AVERAGE_SAMPLES);
            sumMv = 0; count = 0;
            const float combLP8HPF = combHPF.process(combLowPass8(combFilter(raw)));
            const float ma = maHPF.process(movingAverageFilter(raw));
            if (DIAGNOSTIC_MODE) {
                ++frames;
                uint32_t now = millis(), elapsed = now - lastReport;
                if (elapsed >= 1000) {
                    uint32_t acquired = totalSamples;
                    Serial.printf("ADC Hz=%.1f, frames/s=%.1f, queue drops=%lu, read errors=%lu, calibration errors=%lu\n",
                        (acquired-lastTotal)*1000.0/elapsed, frames*1000.0/elapsed,
                        (unsigned long)droppedSamples, (unsigned long)adcReadErrors,
                        (unsigned long)calibrationErrors);
                    lastReport = now; lastTotal = acquired; frames = 0;
                }
            } else {
                // Three CSV fields: CombLPF8HPF, MovingAverageHPF, Raw.
                Serial.printf("%.4f,%.4f,%.4f\n", combLP8HPF, ma, raw);
            }
        }
    }

    void setup() {
        Serial.begin(SERIAL_BAUD);
        delay(1000);
        initializeComb();
        initializeCombLowPass8();
        combHPF.begin();
        maHPF.begin();
        resetMovingAverage();
        checkError(adc_continuous_io_to_channel(ADC_GPIO, &adcUnit, &adcChannel), "ADC mapping");
        checkError(adcUnit == ADC_UNIT_1 ? ESP_OK : ESP_ERR_INVALID_ARG, "ADC unit");
        adc_cali_curve_fitting_config_t cal = {};
        cal.unit_id = adcUnit;
        cal.atten = ADC_ATTENUATION;
        cal.bitwidth = ADC_BITWIDTH_12;
        checkError(adc_cali_create_scheme_curve_fitting(&cal, &calibrationHandle), "ADC calibration");
        adc_continuous_handle_cfg_t handle = {};
        handle.max_store_buf_size = 4096;
        handle.conv_frame_size = ADC_BUFFER_SIZE;
        checkError(adc_continuous_new_handle(&handle, &adcHandle), "ADC handle");
        adc_digi_pattern_config_t pattern = {};
        pattern.atten = ADC_ATTENUATION;
        pattern.channel = adcChannel;
        pattern.unit = adcUnit;
        pattern.bit_width = SOC_ADC_DIGI_MAX_BITWIDTH;
        adc_continuous_config_t config = {};
        config.sample_freq_hz = ADC_HARDWARE_RATE;
        config.conv_mode = ADC_CONV_SINGLE_UNIT_1;
        config.format = ADC_DIGI_OUTPUT_FORMAT_TYPE2;
        config.pattern_num = 1;
        config.adc_pattern = &pattern;
        checkError(adc_continuous_config(adcHandle, &config), "ADC config");
        adcQueue = xQueueCreate(QUEUE_SIZE, sizeof(ADCData));
        checkError(adcQueue ? ESP_OK : ESP_ERR_NO_MEM, "ADC queue");
        checkError(adc_continuous_start(adcHandle), "ADC start");
        checkError(xTaskCreate(acquisitionTask, "ADC", 4096, nullptr, 3, nullptr) == pdPASS ? ESP_OK : ESP_ERR_NO_MEM, "ADC task");
        checkError(xTaskCreate(printingTask, "ECG", 8192, nullptr, 2, nullptr) == pdPASS ? ESP_OK : ESP_ERR_NO_MEM, "ECG task");
    }

    void loop() { delay(1000); }
