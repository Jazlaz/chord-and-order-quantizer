#ifndef OUTPUT_CALIBRATION_H
#define OUTPUT_CALIBRATION_H

#include <stdint.h>

// A checkout without this board's measurements retains the original DAC mapping.
#if defined(__has_include)
#if __has_include("local_cv_measurements.h")
#include "local_cv_measurements.h"
#define HAS_LOCAL_CV_MEASUREMENTS
#endif
#endif
#ifndef HAS_LOCAL_CV_MEASUREMENTS
static const uint16_t *const CV1_MEASURED_MV = nullptr;
static const uint16_t *const CV2_MEASURED_MV = nullptr;
#endif

// Pitch stays in the original 0..4095 units until the final hardware write.
// The measured Cs used integer division on CV1, so their native codes were
// 204, 409, 614 and 819. Account for that truncation before interpolating.
struct PitchOutput {
  uint16_t divisor; // 4 for the XIAO and 1 for the MCP4725.
  const uint16_t *measuredMv; // C1 through C4 on the uncorrected board.

  uint16_t code(float pitch) const {
    const uint16_t fullScale = 4095 / divisor;
    if (pitch <= 0) return 0;
    if (pitch > 4095) pitch = 4095;
    if (!measuredMv || !measuredMv[0] || measuredMv[0] >= measuredMv[1] ||
        measuredMv[1] >= measuredMv[2] || measuredMv[2] >= measuredMv[3])
      return uint16_t(pitch) / divisor;

    // Invert the measured transfer curve. Beyond C4 continue the last slope
    // only as far as the hardware allows. The zero-code floor cannot be
    // subtracted, so join code zero to the corrected C1 for the first octave.
    float mv = pitch * (1000.0f / 819.0f);
    float lookup = mv < 1000.0f ? 1000.0f : mv;
    uint8_t segment = lookup > measuredMv[2] ? 2 : (lookup > measuredMv[1] ? 1 : 0);
    int lo = 819 * (segment + 1) / divisor;
    int hi = 819 * (segment + 2) / divisor;
    float slope = float(hi - lo) / (measuredMv[segment + 1] - measuredMv[segment]);
    float native = lo + (lookup - measuredMv[segment]) * slope;
    if (mv < 1000.0f) native *= mv / 1000.0f;
    if (native <= 0) return 0;
    if (native >= fullScale) return fullScale;
    return uint16_t(native + 0.5f);
  }
};

static const PitchOutput CV1_OUTPUT = {4, CV1_MEASURED_MV};
static const PitchOutput CV2_OUTPUT = {1, CV2_MEASURED_MV};

#endif
