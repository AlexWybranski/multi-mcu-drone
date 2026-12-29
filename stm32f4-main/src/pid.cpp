#include "pid.hpp"

// DEBUG VARIABLES
float debug_real_angle_x, debug_real_angle_y;
float debug_set_angle_x, debug_set_angle_y;
float debug_integralX = 0.0F;
float debug_integralY = 0.0F;
float debug_partP_x = 0.0F;
float debug_partP_y = 0.0F;
float debug_partI_x = 0.0F;
float debug_partI_y = 0.0F;
float debug_partD_x = 0.0F;
float debug_partD_y = 0.0F;
float debug_output_x = 0.0F;
float debug_output_y = 0.0F;

void Pid::outputClamp(float& candidate) {
    using namespace PID_SETUP;

    if (candidate > MAX_PID_OUTPUT) {
        candidate = MAX_PID_OUTPUT;
    }

    if (candidate < MIN_PID_OUTPUT) {
        candidate = MIN_PID_OUTPUT;
    }
}

void Pid::antiWindup(float& out_I, float& integral, float currentIntegral) {
    using namespace PID_SETUP;

    if(out_I > MAX_I) {
        out_I = MAX_I;
        integral -= currentIntegral;
    }

    if (out_I < MIN_I) {
        out_I = MIN_I;
        integral -= currentIntegral;
    }
}

float Pid::filterD(float& currentD, float& lastD) {
    float filteredD{0.0F};

    filteredD = (alphaD * currentD) + ((1 - alphaD) * lastD);

    return filteredD;
}

void Pid::calculateAxisValuesAcc(ImuDataNormalized& imuData) {
    acc.x = atan2f(imuData.acc_y, sqrtf((imuData.acc_z * imuData.acc_z) + (imuData.acc_x * imuData.acc_x))) * RadianToDegree;
    acc.y = atan2f((imuData.acc_x * -1), sqrtf((imuData.acc_z * imuData.acc_z) + (imuData.acc_y * imuData.acc_y))) * RadianToDegree;
}

void Pid::calculateAxisValuesGyro(ImuDataNormalized& imuData) {
    gyro.x = imuData.gyro_x * PID_SETUP::dt;
    gyro.y = imuData.gyro_y * PID_SETUP::dt;
}

void Pid::complementaryFilter() {
    realAngle.y = (alpha * (realAngle.y + gyro.y) + (1 - alpha) * acc.y);
    realAngle.x = alpha * (realAngle.x + gyro.x) + (1 - alpha) * acc.x;

    // DEBUG VARIABLES
    debug_real_angle_x = realAngle.x;
    debug_real_angle_y = realAngle.y;
}

void Pid::inputToAngle(int16_t roll, int16_t pitch) {
    setAngle.x = static_cast<float>(roll) * PID_SETUP::SCALE;
    setAngle.y = static_cast<float>(pitch) * PID_SETUP::SCALE;

    // DEBUG VARIABLES
    debug_set_angle_x = setAngle.x;
    debug_set_angle_y = setAngle.y;
}

void Pid::calculatePID() {
    using namespace PID_SETUP;

    float outP_x{0.0F}, outI_x{0.0F}, outD_x{0.0F};
    float outP_y{0.0F}, outI_y{0.0F}, outD_y{0.0F};

    // ERRORS
    float errorY = setAngle.y - (realAngle.y + 2.4F);
    float errorX = setAngle.x - realAngle.x;

    // P
    outP_x = Kp * errorX;
    outP_y = Kp * errorY;

    // I
    float currentIntegralX = (errorX * dt);
    float currentIntegralY = (errorY * dt);
    integralX += currentIntegralX;
    integralY += currentIntegralY;

    outI_x = Ki * integralX;
    outI_y = Ki * integralY;

    antiWindup(outI_x, integralX, currentIntegralX);
    antiWindup(outI_y, integralY, currentIntegralY);

    // D
    float currentD_x{0.0F}, currentD_y{0.0F};

    currentD_x = Kd * (errorX - prevErrorX) / dt;
    currentD_y = Kd * (errorY - prevErrorY) / dt;

    outD_x = filterD(currentD_x, lastD_x);
    outD_y = filterD(currentD_y, lastD_y);

    lastD_x = outD_x;
    lastD_y = outD_y;

    // ACCUMULATE
    prevErrorX = errorX;
    prevErrorY = errorY;

    float outRoll = outP_x + outI_x + outD_x;
    float outPitch = outP_y + outI_y + outD_y;

    // CLAMP AND ANTI-WINDUP
    outputClamp(outRoll);
    outputClamp(outPitch);

    // DEBUG
    debug_integralX = integralX;
    debug_integralY = integralY;
    debug_partP_x = outP_x;
    debug_partP_y = outP_y;
    debug_partI_x = outI_x;
    debug_partI_y = outI_y;
    debug_partD_x = outD_x;
    debug_partD_y = outD_y;
    debug_output_x = outRoll;
    debug_output_y = outPitch;

    // OUTPUT
    pidOutput.roll = outRoll;
    pidOutput.pitch = outPitch;
}

void Pid::resetIntegrals() {
    integralX = 0.0F;
    integralY = 0.0F;
}