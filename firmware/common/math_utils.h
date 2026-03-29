/**
 * @file math_utils.h
 * @brief Shared math helpers used across the firmware.
 *
 * Provides a clamping function and degree/radian conversion macros so that
 * every module uses the same definitions instead of rolling its own.
 */
#ifndef MATH_UTILS_H
#define MATH_UTILS_H

#ifndef PI_F
#define PI_F 3.14159265358979323846f
#endif

/** Convert degrees to radians. */
#define DEG_TO_RAD(deg) ((deg) * (PI_F / 180.0f))

/** Convert radians to degrees. */
#define RAD_TO_DEG(rad) ((rad) * (180.0f / PI_F))

/**
 * Clamp a float to [lo, hi].
 *
 * Returns lo if value < lo, hi if value > hi, otherwise value unchanged.
 * Used everywhere we need to limit a signal: PID output, motor duty, integral
 * windup, etc.
 */
static inline float clampf(float value, float lo, float hi)
{
    if (value < lo)
    {
        return lo;
    }

    if (value > hi)
    {
        return hi;
    }

    return value;
}

#endif /* MATH_UTILS_H */
