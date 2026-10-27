#ifndef RANDOM_H
#define RANDOM_H

#include <cmath>

#include <Eigen/Geometry>

inline unsigned int pcg_hash(unsigned int &seed)
{
    unsigned int state = seed;
    seed = seed * 747796405u + 2891336453u;
    unsigned int word = ((state >> ((state >> 28u) + 4u)) ^ state) * 277803737u;
    return (word >> 22u) ^ word;
}

inline float random_float(unsigned int &seed)
{
    // Return [0, 1) so jittered samples never leave their pixel.
    return static_cast<float>(pcg_hash(seed) >> 8u) *
           (1.0f / 16777216.0f);
}

inline Eigen::Vector3f random_unit_vector(unsigned int &seed)
{
    while (true)
    {
        const Eigen::Vector3f candidate{
            2.0f * random_float(seed) - 1.0f,
            2.0f * random_float(seed) - 1.0f,
            2.0f * random_float(seed) - 1.0f};
        const float length_squared = candidate.squaredNorm();

        if (length_squared > 0.0f && length_squared <= 1.0f)
            return candidate / std::sqrt(length_squared);
    }
}


#endif
