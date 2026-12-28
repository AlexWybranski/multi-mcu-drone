#include "imu.hpp"
#include "dma.hpp"

float debug_acc_x{};
float debug_acc_y{};
float debug_acc_z{};
float debug_gyro_x{};
float debug_gyro_y{};
float debug_gyro_z{};

bool initImu(SpiHandle &spi) {
    std::array<uint8_t, DMA_SETUP::SPI_NDTR_VAL> imuData{};

    spi.POLLread_write(LSM6DS3::sanityCheck.data(), imuData.data(), LSM6DS3::SPI_CONFIG_SEQUENCE_LENGTH, false);
    if (imuData[1] != LSM6DS3::WHO_AM_I_VALUE) {
        return false;
    }

    spi.POLLread_write(LSM6DS3::ctrl3_c_conf_array.data(), imuData.data(), LSM6DS3::SPI_CONFIG_SEQUENCE_LENGTH, true);
    spi.POLLread_write(LSM6DS3::ctrl4_c_conf_array.data(), imuData.data(), LSM6DS3::SPI_CONFIG_SEQUENCE_LENGTH, true);
    spi.POLLread_write(LSM6DS3::ctrl6_c_conf_array.data(), imuData.data(), LSM6DS3::SPI_CONFIG_SEQUENCE_LENGTH, true);
    spi.POLLread_write(LSM6DS3::ctrl1_xl_conf_array.data(), imuData.data(), LSM6DS3::SPI_CONFIG_SEQUENCE_LENGTH, true);
    spi.POLLread_write(LSM6DS3::ctrl8_xl_conf_array.data(), imuData.data(), LSM6DS3::SPI_CONFIG_SEQUENCE_LENGTH, true);
    spi.POLLread_write(LSM6DS3::ctrl2_g_conf_array.data(), imuData.data(), LSM6DS3::SPI_CONFIG_SEQUENCE_LENGTH, true);

    return true;
}

void normalizeDataFromImu(ImuTelemetry& imu, ImuDataNormalized& imuDataOut) {
    imuDataOut.acc_y = (static_cast<float>(imu.acc_x) * LSM6DS3::Sensivity::LINEAR) * (-1.0F);
    imuDataOut.acc_x = (static_cast<float>(imu.acc_y) * LSM6DS3::Sensivity::LINEAR) * (-1.0F);
    imuDataOut.acc_z = (static_cast<float>(imu.acc_z) * LSM6DS3::Sensivity::LINEAR) * (-1.0F);
    imuDataOut.gyro_y = (static_cast<float>(imu.gyro_x) * LSM6DS3::Sensivity::ANGULAR) * (-1.0F);
    imuDataOut.gyro_x = (static_cast<float>(imu.gyro_y) * LSM6DS3::Sensivity::ANGULAR) * (-1.0F);
    imuDataOut.gyro_z = (static_cast<float>(imu.gyro_z) * LSM6DS3::Sensivity::ANGULAR) * (-1.0F);

    debug_acc_x = (static_cast<float>(imu.acc_x) * LSM6DS3::Sensivity::LINEAR) * (-1.0F);
    debug_acc_y = (static_cast<float>(imu.acc_y) * LSM6DS3::Sensivity::LINEAR) * (-1.0F);
    debug_acc_z = (static_cast<float>(imu.acc_z) * LSM6DS3::Sensivity::LINEAR) * (-1.0F);
    debug_gyro_x = (static_cast<float>(imu.gyro_x) * LSM6DS3::Sensivity::ANGULAR) * (-1.0F);
    debug_gyro_y = (static_cast<float>(imu.gyro_y) * LSM6DS3::Sensivity::ANGULAR) * (-1.0F);
    debug_gyro_z = (static_cast<float>(imu.gyro_z) * LSM6DS3::Sensivity::ANGULAR) * (-1.0F);
}