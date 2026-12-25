/*
  ==============================================================================

    SpectralModelInlines.h
    Inline method definitions for NEURONiK::Common::SpectralModel.

  ==============================================================================
*/

#pragma once

namespace NEURONiK::Common {

inline float SpectralModel::offsetScaleAt (float baseHz) const noexcept
{
    if (! offsetsTranspose) return 1.0f;

    const float root = offsetRootHz > 0.0f ? offsetRootHz : frameSpanHz;
    return root > 0.0f ? baseHz / root : 1.0f;
}

inline float SpectralModel::ampAt (int frame, int partial) const noexcept
{
    return frame <= 0 ? amplitudes[(size_t) partial]
                      : extraAmps[(size_t) frame - 1][(size_t) partial];
}

inline float SpectralModel::offsetAt (int frame, int partial) const noexcept
{
    return frame <= 0 ? frequencyOffsets[(size_t) partial]
                      : extraOffsets[(size_t) frame - 1][(size_t) partial];
}

inline float* SpectralModel::ampsOf (int frame) noexcept
{
    return frame <= 0 ? amplitudes.data() : extraAmps[(size_t) frame - 1].data();
}

inline float* SpectralModel::offsetsOf (int frame) noexcept
{
    return frame <= 0 ? frequencyOffsets.data() : extraOffsets[(size_t) frame - 1].data();
}

inline float SpectralModel::f0At (int frame) const noexcept
{
    return frame <= 0 ? frameSpanHz : extraF0[(size_t) frame - 1];
}

inline void SpectralModel::setF0At (int frame, float f0Hz) noexcept
{
    if (frame >= 1 && frame < kMaxFrames)
        extraF0[(size_t) frame - 1] = f0Hz;
}

inline const float* SpectralModel::ampsOf (int frame) const noexcept
{
    return frame <= 0 ? amplitudes.data() : extraAmps[(size_t) frame - 1].data();
}

inline const float* SpectralModel::offsetsOf (int frame) const noexcept
{
    return frame <= 0 ? frequencyOffsets.data() : extraOffsets[(size_t) frame - 1].data();
}

inline void SpectralModel::setLayerCount (int layers) noexcept
{
    layerCount = jlimitVal (1, kMaxLayers, layers);
}

inline int SpectralModel::numFramesOf (int layer) const noexcept
{
    if (layer <= 0) return frameCount;

    return extraLayers[(size_t) (jlimitVal (1, kMaxLayers - 1, layer) - 1)].frameCount;
}

inline void SpectralModel::setNumFramesOf (int layer, int frames) noexcept
{
    const int count = jlimitVal (1, kMaxFrames, frames);

    if (layer <= 0) { frameCount = count; return; }

    extraLayers[(size_t) (jlimitVal (1, kMaxLayers - 1, layer) - 1)].frameCount = count;
}

inline float SpectralModel::ampAt (int layer, int frame, int partial) const noexcept
{
    return ampsOf (layer, frame)[(size_t) partial];
}

inline float SpectralModel::offsetAt (int layer, int frame, int partial) const noexcept
{
    return offsetsOf (layer, frame)[(size_t) partial];
}

inline const float* SpectralModel::ampsOf (int layer, int frame) const noexcept
{
    const int l = jlimitVal (0, kMaxLayers - 1, layer);
    const int f = jlimitVal (0, kMaxFrames - 1, frame);

    return l == 0 ? ampsOf (f)
                  : extraLayers[(size_t) (l - 1)].amplitudes[(size_t) f].data();
}

inline float* SpectralModel::ampsOf (int layer, int frame) noexcept
{
    const int l = jlimitVal (0, kMaxLayers - 1, layer);
    const int f = jlimitVal (0, kMaxFrames - 1, frame);

    return l == 0 ? ampsOf (f)
                  : extraLayers[(size_t) (l - 1)].amplitudes[(size_t) f].data();
}

inline const float* SpectralModel::offsetsOf (int layer, int frame) const noexcept
{
    const int l = jlimitVal (0, kMaxLayers - 1, layer);
    const int f = jlimitVal (0, kMaxFrames - 1, frame);

    return l == 0 ? offsetsOf (f)
                  : extraLayers[(size_t) (l - 1)].frequencyOffsets[(size_t) f].data();
}

inline float* SpectralModel::offsetsOf (int layer, int frame) noexcept
{
    const int l = jlimitVal (0, kMaxLayers - 1, layer);
    const int f = jlimitVal (0, kMaxFrames - 1, frame);

    return l == 0 ? offsetsOf (f)
                  : extraLayers[(size_t) (l - 1)].frequencyOffsets[(size_t) f].data();
}

inline float SpectralModel::f0At (int layer, int frame) const noexcept
{
    const int l = jlimitVal (0, kMaxLayers - 1, layer);
    const int f = jlimitVal (0, kMaxFrames - 1, frame);

    return l == 0 ? f0At (f) : extraLayers[(size_t) (l - 1)].f0[(size_t) f];
}

inline void SpectralModel::setF0At (int layer, int frame, float f0Hz) noexcept
{
    const int l = jlimitVal (0, kMaxLayers - 1, layer);
    const int f = jlimitVal (0, kMaxFrames - 1, frame);

    if (l == 0) { setF0At (f, f0Hz); return; }

    extraLayers[(size_t) (l - 1)].f0[(size_t) f] = f0Hz;
}

inline float SpectralModel::frameWeightAt (int layer, int frame) const noexcept
{
    const int l = jlimitVal (0, kMaxLayers - 1, layer);
    const int f = jlimitVal (0, kMaxFrames - 1, frame);

    return layerFrameWeights[(size_t) l][(size_t) f];
}

inline void SpectralModel::setFrameWeightAt (int layer, int frame, float weight) noexcept
{
    const int l = jlimitVal (0, kMaxLayers - 1, layer);
    const int f = jlimitVal (0, kMaxFrames - 1, frame);

    layerFrameWeights[(size_t) l][(size_t) f] = jlimitVal (0.0f, 1.0f, weight);
}

inline float SpectralModel::layerWeightAt (int layer) const noexcept
{
    return layerWeights[(size_t) jlimitVal (0, kMaxLayers - 1, layer)];
}

inline void SpectralModel::setLayerWeightAt (int layer, float weight) noexcept
{
    layerWeights[(size_t) jlimitVal (0, kMaxLayers - 1, layer)] =
        jlimitVal (0.0f, 1.0f, weight);
}

inline const ModelString& SpectralModel::layerNameAt (int layer) const noexcept
{
    return layerNames[(size_t) jlimitVal (0, kMaxLayers - 1, layer)];
}

inline void SpectralModel::setLayerNameAt (int layer, const ModelString& name)
{
    layerNames[(size_t) jlimitVal (0, kMaxLayers - 1, layer)] = name;
}

} // namespace NEURONiK::Common
