#include <Wire.h>
#include <math.h>

// MPU-9250 registers
#define MPU_ADDR 0x68
#define MPU_PWR_MGMT_1 0x6B
#define MPU_ACCEL_CONFIG 0x1C
#define MPU_GYRO_CONFIG 0x1B
#define MPU_ACCEL_XOUT_H 0x3B
#define MPU_GYRO_XOUT_H 0x43

// MPU-9250 specific registers for magnetometer
#define MPU_I2C_MST_CTRL 0x24
#define MPU_I2C_SLV0_ADDR 0x25
#define MPU_I2C_SLV0_REG 0x26
#define MPU_I2C_SLV0_CTRL 0x27
#define MPU_I2C_SLV0_DO 0x63
#define MPU_USER_CTRL 0x6A
#define MPU_INT_PIN_CFG 0x37

// AK8963 (magnetometer) registers
#define AK8963_ADDR 0x0C
#define AK8963_WIA 0x00
#define AK8963_CNTL1 0x0A
#define AK8963_ASAX 0x10
#define AK8963_ST1 0x02
#define AK8963_HXL 0x03

// Sensor settings (default ranges)
const float ACCEL_SENSITIVITY = 16384.0; // +/- 2g
const float GYRO_SENSITIVITY = 131.0; // +/- 250 dps
const float MAG_SENSITIVITY = 0.6; // 16-bit output, +/- 4800 uT range

// Complementary filter ratio
const float COMP_FILTER_RATIO = 0.98;

float roll = 0, pitch = 0, yaw = 0;
unsigned long lastTime;

// Gyro and Magnetometer offsets/scalers
float gx_offset = 0, gy_offset = 0, gz_offset = 0;
float mx_offset = 0, my_offset = 0, mz_offset = 0;
float mag_x_scale, mag_y_scale, mag_z_scale;

// Low-pass filter for accelerometer
float rollAcc_LPF = 0, pitchAcc_LPF = 0;

// Function to write to MPU-9250 registers
void writeReg(uint8_t reg, uint8_t val) {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(reg);
  Wire.write(val);
  Wire.endTransmission();
}

// Function to read from MPU-9250 registers
void readBytes(uint8_t startReg, uint8_t count, uint8_t *dest) {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(startReg);
  Wire.endTransmission(false); // Do not release the bus
  Wire.requestFrom((int)MPU_ADDR, (int)count);
  for (uint8_t i = 0; i < count; i++) {
    dest[i] = Wire.read();
  }
}

// Function to write to AK8963 registers via MPU's I2C Master
void writeMagReg(uint8_t reg, uint8_t val) {
  writeReg(MPU_I2C_SLV0_ADDR, AK8963_ADDR);
  writeReg(MPU_I2C_SLV0_REG, reg);
  writeReg(MPU_I2C_SLV0_DO, val);
}

// Function to read from AK8963 registers via MPU's I2C Master
void readMagBytes(uint8_t startReg, uint8_t count, uint8_t *dest) {
  writeReg(MPU_I2C_SLV0_ADDR, AK8963_ADDR | 0x80); // Set R/W bit to read
  writeReg(MPU_I2C_SLV0_REG, startReg);
  writeReg(MPU_I2C_SLV0_CTRL, count | 0x80); // Enable I2C and set byte count
  delay(10);
  readBytes(MPU_I2C_SLV0_DO, count, dest);
}

// Combine two bytes into a 16-bit signed integer
int16_t toInt16(uint8_t h, uint8_t l) {
  return (int16_t)((h << 8) | l);
}

// Gyroscope calibration
void calibrateGyro(int samples = 1000) {
  long gx_sum = 0, gy_sum = 0, gz_sum = 0;
  uint8_t buf[6];

  for (int i = 0; i < samples; i++) {
    readBytes(MPU_GYRO_XOUT_H, 6, buf);
    int16_t gx_raw = toInt16(buf[0], buf[1]);
    int16_t gy_raw = toInt16(buf[2], buf[3]);
    int16_t gz_raw = toInt16(buf[4], buf[5]);

    gx_sum += gx_raw;
    gy_sum += gy_raw;
    gz_sum += gz_raw;
    delay(2);
  }

  gx_offset = (float)gx_sum / samples;
  gy_offset = (float)gy_sum / samples;
  gz_offset = (float)gz_sum / samples;
}

// Magnetometer calibration to find offsets
void calibrateMag() {
  Serial.println("Calibrating magnetometer. Move the MPU in a figure-eight pattern for 10 seconds.");
  long start_time = millis();
  int16_t mx_min = 32767, my_min = 32767, mz_min = 32767;
  int16_t mx_max = -32768, my_max = -32768, mz_max = -32768;
  uint8_t buf[6];
  
  while (millis() - start_time < 10000) {
    readMagBytes(AK8963_HXL, 6, buf);
    int16_t mx_raw = toInt16(buf[1], buf[0]);
    int16_t my_raw = toInt16(buf[3], buf[2]);
    int16_t mz_raw = toInt16(buf[5], buf[4]);
    
    mx_min = min(mx_min, mx_raw);
    my_min = min(my_min, my_raw);
    mz_min = min(mz_min, mz_raw);
    mx_max = max(mx_max, mx_raw);
    my_max = max(my_max, my_raw);
    mz_max = max(mz_max, mz_raw);
    delay(50);
  }
  
  mx_offset = (float)(mx_min + mx_max) / 2.0;
  my_offset = (float)(my_min + my_max) / 2.0;
  mz_offset = (float)(mz_min + mz_max) / 2.0;

  Serial.println("Magnetometer calibration complete.");
  Serial.print("X offset: "); Serial.println(mx_offset);
  Serial.print("Y offset: "); Serial.println(my_offset);
  Serial.print("Z offset: "); Serial.println(mz_offset);
}

// MPU-9250 and AK8963 initialization
void mpuInit() {
  // Wake up MPU-9250
  writeReg(MPU_PWR_MGMT_1, 0x00);
  delay(100);

  // Configure accelerometer and gyroscope ranges
  writeReg(MPU_ACCEL_CONFIG, 0x00); // +/- 2g
  writeReg(MPU_GYRO_CONFIG, 0x00); // +/- 250 dps
  
  // Set sample rate divider to 0 (default is 1kHz)
  writeReg(0x19, 0x00);

  // Enable I2C bypass mode to directly access the magnetometer
  writeReg(MPU_INT_PIN_CFG, 0x22); 
  writeReg(MPU_USER_CTRL, 0x00); 
  
  // Read magnetometer sensitivity adjustment values
  uint8_t as_buf[3];
  readMagBytes(AK8963_ASAX, 3, as_buf);
  mag_x_scale = (((float)as_buf[0] - 128.0) / 256.0 + 1.0);
  mag_y_scale = (((float)as_buf[1] - 128.0) / 256.0 + 1.0);
  mag_z_scale = (((float)as_buf[2] - 128.0) / 256.0 + 1.0);

  // Configure magnetometer for 16-bit continuous measurement
  writeMagReg(AK8963_CNTL1, 0x16);
}

void setup() {
  Wire.begin();
  Serial.begin(115200); 
  mpuInit();

  Serial.println("Calibrating gyroscope... Keep MPU still.");
  calibrateGyro(1000);
  Serial.println("Calibration complete.");

  calibrateMag();

  lastTime = millis();
}

void loop() {
  uint8_t accel_gyro_buf[14];
  uint8_t mag_buf[7];
  
  readBytes(MPU_ACCEL_XOUT_H, 14, accel_gyro_buf);
  readMagBytes(AK8963_HXL, 7, mag_buf);
  
  // --- Read and Process Accelerometer Data ---
  int16_t ax_raw = toInt16(accel_gyro_buf[0], accel_gyro_buf[1]);
  int16_t ay_raw = toInt16(accel_gyro_buf[2], accel_gyro_buf[3]);
  int16_t az_raw = toInt16(accel_gyro_buf[4], accel_gyro_buf[5]);
  float ax = ax_raw / ACCEL_SENSITIVITY;
  float ay = ay_raw / ACCEL_SENSITIVITY;
  float az = az_raw / ACCEL_SENSITIVITY;
  
  // --- Read and Process Gyroscope Data ---
  int16_t gx_raw = toInt16(accel_gyro_buf[8], accel_gyro_buf[9]);
  int16_t gy_raw = toInt16(accel_gyro_buf[10], accel_gyro_buf[11]);
  int16_t gz_raw = toInt16(accel_gyro_buf[12], accel_gyro_buf[13]);
  float gx = (gx_raw - gx_offset) / GYRO_SENSITIVITY;
  float gy = (gy_raw - gy_offset) / GYRO_SENSITIVITY;
  float gz = (gz_raw - gz_offset) / GYRO_SENSITIVITY;
  
  // --- Read and Process Magnetometer Data ---
  int16_t mx_raw = toInt16(mag_buf[1], mag_buf[0]);
  int16_t my_raw = toInt16(mag_buf[3], mag_buf[2]);
  int16_t mz_raw = toInt16(mag_buf[5], mag_buf[4]);
  
  // Apply hard-iron offsets and sensitivity scalers
  float corrected_mx = (mx_raw - mx_offset) * mag_x_scale;
  float corrected_my = (my_raw - my_offset) * mag_y_scale;
  
  // --- Calculate Angles ---
  unsigned long now = millis();
  float dt = (now - lastTime) / 1000.0;
  lastTime = now;
  
  // Angles from accelerometer (in degrees)
  float rollAcc = atan2(ay, az) * 180 / PI;
  float pitchAcc = atan2(-ax, sqrt(ay * ay + az * az)) * 180 / PI;

  // Apply a simple low-pass filter to the accelerometer angles
  float acc_alpha = 0.5; // This value needs tuning
  rollAcc_LPF = (1 - acc_alpha) * rollAcc_LPF + acc_alpha * rollAcc;
  pitchAcc_LPF = (1 - acc_alpha) * pitchAcc_LPF + acc_alpha * pitchAcc;

  // Angles from magnetometer (in degrees)
  // Yaw calculation using magnetometer
  float mag_yaw = atan2(corrected_my, corrected_mx) * 180 / PI;
  // Normalize the angle to be from -180 to 180
  if (mag_yaw > 180) mag_yaw -= 360;
  if (mag_yaw < -180) mag_yaw += 360;

  // --- Sensor Fusion using Complementary Filter ---
  roll = COMP_FILTER_RATIO * (roll + gx * dt) + (1 - COMP_FILTER_RATIO) * rollAcc_LPF;
  pitch = COMP_FILTER_RATIO * (pitch + gy * dt) + (1 - COMP_FILTER_RATIO) * pitchAcc_LPF;
  
  // Yaw correction using the magnetometer
  yaw = COMP_FILTER_RATIO * (yaw + gz * dt) + (1 - COMP_FILTER_RATIO) * mag_yaw;

  // Output formatted data for Serial Plotter and Processing
  Serial.print(roll); 
  Serial.print("\t");
  Serial.print(pitch);
  Serial.print("\t");
  Serial.println(yaw);
}
