#include <Adafruit_ADS1X15.h>
#include <cmath> // Diperlukan untuk sqrt

// =======================
// KONFIGURASI HARDWARE & GEOPHONE (HARAP GANTI NILAI INI)
// =======================

Adafruit_ADS1115 ads; 

// 1. Sensitivitas nominal Geofon (V / (m/s))
const float GEOPHONE_SENSITIVITY = 28.8; // Contoh: Ganti dengan nilai datasheet Anda!

// 2. Gain Penguat (Amplifier)
const float AMPLIFIER_GAIN = 50.0; // Contoh: Ganti dengan nilai gain sirkuit Anda!

// 3. Durasi pengambilan sampel untuk streaming data ke Python
const int LOGGING_DURATION_SECONDS = 10; 


#define ADS_GAIN_SETTING GAIN_ONE
const float ADS_FSR_MV = 4096.0; 
const float ADC_STEPS = 32768.0;

// Variabel internal
const int NUM_SAMPLES = 1000; 
float multiplier_mV = 0.0; 


// =======================
// SETUP
// =======================
void setup(void) {
  delay(1000);

  Serial.begin(9600);
  while (!Serial) delay(10); 
  delay(500);
  
  Serial.println("Validasi Skala & Noise Geofon Dimulai.");

  if (!ads.begin()) {
    Serial.println("Gagal menemukan chip ADS. Periksa I2C.");
    while (1);
  }

  // Atur Full Scale Range (FSR) atau Gain PGA.
  // GAIN_1 = FSR +/- 4.096V. PASTIKAN INI SESUAI DENGAN RANGKAIAN ANDA!
  ads.setGain(ADS_GAIN_SETTING); 
  
  multiplier_mV = ADS_FSR_MV / ADC_STEPS;
  
  Serial.print("ADS1115 Multiplier (mV/bit): "); Serial.println(multiplier_mV);
  Serial.println("----------------------------------------------------------");
  Serial.println("Kirim: 'S' (Uji Skala), 'N' (Uji Noise), 'L' (Streaming ke Python).");
}


// =ATUR ULANG LOOP UTAMA UNTUK MENGAMBIL PERINTAH=
void loop(void) {
  if (Serial.available()) {
    char command = Serial.read();
    
    if (command == 'S' || command == 's') {
      delay(100); 
      runScaleTest();
    } else if (command == 'N' || command == 'n') {
      delay(100);
      runNoiseTest();
    } else if (command == 'L' || command == 'l') { 
      delay(100);
      streamData();
    }
  }
}

// =======================
// FUNGSI PENGUJIAN SKALA SINYAL (AC, A0-A1 Diferensial)
// =======================
void runScaleTest() {
  Serial.println("\n--- MODE UJI SKALA SINYAL (AC, A0-A1 Diferensial) ---");
  Serial.println("PASTIKAN FUNCTION GENERATOR (SINUS) TERHUBUNG ke A0(+) dan A1(-).");
  
  long minVal = 32767; 
  long maxVal = -32768; 
  
  for (int i = 0; i < NUM_SAMPLES; i++) {
    // Baca selisih A0 - A1
    int16_t adc_reading = ads.readADC_Differential_0_1(); 
    
    if (adc_reading < minVal) {
      minVal = adc_reading;
    }
    if (adc_reading > maxVal) {
      maxVal = adc_reading;
    }
    delay(1); 
  }
  
  // 1. Hitung Vpp Terukur (V)
  long adc_vpp = maxVal - minVal;
  float measured_vpp_V = (adc_vpp * multiplier_mV) / 1000.0;
  
  // 2. Hitung Kecepatan Terukur (m/s)
  // v_ukur = Vpp_terukur / (Sensitivitas * Gain)
  float total_factor = GEOPHONE_SENSITIVITY * AMPLIFIER_GAIN;
  float measured_velocity = measured_vpp_V / total_factor;
  
  Serial.println("\n--- Hasil Perhitungan Skala ---");
  Serial.print("Vpp Terukur oleh ADC (V): "); Serial.println(measured_vpp_V, 4);
  Serial.print("Kecepatan Terukur (m/s): "); Serial.println(measured_velocity, 6);
  Serial.println("----------------------------------------");
}

// =======================
// FUNGSI PENGUJIAN NOISE FLOOR
// =======================
void runNoiseTest() {
  Serial.println("\n--- MODE UJI NOISE FLOOR (A0-A1 Diferensial) ---");
  Serial.println("PASTIKAN GEOPHONE DI LOKASI TENANG ATAU DIGANTI RESISTOR.");
  
  float sum_sq = 0.0;
  float sum = 0.0;
  float current_velocity;
  
  for (int i = 0; i < NUM_SAMPLES; i++) {
    int16_t adc_reading = ads.readADC_Differential_0_1(); 
    
    // 1. Konversi ADC ke Volt
    float measured_v_V = (float)adc_reading * multiplier_mV / 1000.0;
    
    // 2. Konversi Volt ke Kecepatan (m/s)
    float total_factor = GEOPHONE_SENSITIVITY * AMPLIFIER_GAIN;
    current_velocity = measured_v_V / total_factor;
    
    sum += current_velocity;
    sum_sq += current_velocity * current_velocity;
    
    delay(1); 
  }
  
  // Hitung Statistik
  float mean = sum / NUM_SAMPLES;
  float std_dev = sqrt((sum_sq / NUM_SAMPLES) - (mean * mean)); // Noise Floor
  
  Serial.println("\n--- Hasil Perhitungan Noise Floor ---");
  Serial.print("Kecepatan Rata-rata (m/s): "); Serial.println(mean, 6);
  Serial.print("Noise Floor (Std Dev) (m/s): "); Serial.println(std_dev, 6);
  Serial.println("----------------------------------------");
}

// =======================
// FUNGSI UNTUK STREAMING DATA MENTAH ADC
// =======================
void streamData() {
  Serial.println("\n--- MODE DATA STREAMING (A0-A1 Diferensial) ---");
  Serial.println("Memulai streaming data selama 10 detik. Siapkan skrip Python/Octave Anda.");
  
  unsigned long startTime = millis();
  unsigned long endTime = startTime + (LOGGING_DURATION_SECONDS * 1000);
  
  Serial.println("TIME_MS,ADC_READING");
  
  while (millis() < endTime) {
    int16_t adc_reading = ads.readADC_Differential_0_1(); 
    
    Serial.print(millis() - startTime); 
    Serial.print(",");
    Serial.println(adc_reading);
    
    delay(1); // Hapus atau atur delay untuk mengontrol frekuensi sampel
  }
  
  Serial.println("--- STREAMING SELESAI ---");
  Serial.println("Lanjut ke mode lain? Kirim 'S', 'N', atau 'L'.");
}