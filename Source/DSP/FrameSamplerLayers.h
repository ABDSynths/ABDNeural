#pragma once

namespace NEURONiK::Common {

// ====================== FASE 11.3: muestreo POR CAPA ======================

/** @brief Los tres z del motor, uno por capa (morphZ, morphZ2, morphZ3). */
using LayerMorphZ = std::array<float, SpectralModel::kMaxLayers>;

/** @brief Ganancia de cada capa en el frame efectivo (1.0 = entera, 0.0 = callada). */
using LayerGains = std::array<float, SpectralModel::kMaxLayers>;

/** @brief Todas las ganancias a 1.0: cada capa suena entera (el legado). */
inline LayerGains restLayerGains() noexcept
{
    LayerGains g {};
    g.fill (1.0f);
    return g;
}

/** @brief Todos los z a 0: el reposo de todo el legado (frame canonico). */
inline LayerMorphZ restLayerMorphZ() noexcept
{
    LayerMorphZ z {};
    z.fill (0.0f);
    return z;
}

/** @brief Peso de la capa `layer` en el frame k: mezcla estatica x temporal. */
inline float layerFrameGain (const SpectralModel& src, int layer, int k) noexcept
{
    return src.layerWeightAt (layer) * src.frameWeightAt (layer, k);
}

/** @brief Copia el frame k de la capa `layer` a `out`, con los pesos de la capa. */
inline void copyLayerFrame (const SpectralModel& src, int layer, int k, SpectralModel& out) noexcept
{
    const float gain = layerFrameGain (src, layer, k);
    const float* a = src.ampsOf (layer, k);
    const float* o = src.offsetsOf (layer, k);

    for (int i = 0; i < 64; ++i)
    {
        out.amplitudes[(size_t) i]       = a[i] * gain;
        out.frequencyOffsets[(size_t) i] = o[i];
    }
}

/** @brief Interpola la CAPA `layer` de `src` en el punto z (0..1). */
inline void sampleLayerFrame (const SpectralModel& src, int layer, float z, SpectralModel& out) noexcept
{
    const int n = src.numFramesOf (layer);
    const float gain = src.layerWeightAt (layer);

    out.frameCount = 1;
    out.isValid = src.isValid;
    out.offsetsTranspose = src.offsetsTranspose;
    out.offsetRootHz = src.frameSpanHz;

    if (n <= 1)
    {
        const float weight = gain * src.frameWeightAt (layer, 0);
        const float* a = src.ampsOf (layer, 0);
        const float* o = src.offsetsOf (layer, 0);

        for (int i = 0; i < 64; ++i)
        {
            out.amplitudes[(size_t) i]       = a[i] * weight;
            out.frequencyOffsets[(size_t) i] = o[i];
        }

        out.frameF0 = 0.0f;
        return;
    }

    if (z <= 0.0f) { copyLayerFrame (src, layer, 0, out); out.frameF0 = 0.0f; return; }
    if (z >= 1.0f) { copyLayerFrame (src, layer, n - 1, out); out.frameF0 = 0.0f; return; }

    const float t = std::clamp (z, 0.0f, 1.0f) * (float) (n - 1);
    const int i0 = (int) t;
    const float frac = t - (float) i0;

    const float w0 = src.frameWeightAt (layer, i0);
    const float w1 = src.frameWeightAt (layer, i0 + 1);
    const float weight = gain * (w0 + (w1 - w0) * frac);

    const float* a0   = src.ampsOf (layer, i0);
    const float* a1   = src.ampsOf (layer, i0 + 1);
    const float* off0 = src.offsetsOf (layer, i0);
    const float* off1 = src.offsetsOf (layer, i0 + 1);

    const float f0a = src.f0At (layer, i0);
    const float f0b = src.f0At (layer, i0 + 1);
    float ratio = 1.0f;
    if (f0a > 0.0f && f0b > 0.0f)
        ratio = std::exp2 ((std::log2 (f0b) - std::log2 (f0a)) * frac);
    out.frameF0 = f0b > 0.0f ? f0a * ratio : 0.0f;

    const float span = src.frameSpanHz > 0.0f ? src.frameSpanHz : 0.0f;

    for (int i = 0; i < 64; ++i)
    {
        out.amplitudes[(size_t) i] = (a0[i] + (a1[i] - a0[i]) * frac) * weight;

        const float fallback = (float) (i + 1);
        const float gap      = span > 0.0f ? span : fallback;
        const float d        = off1[i] - off0[i];
        const float wrapped  = (d >  0.5f * gap) ? d - gap
                             : (d < -0.5f * gap) ? d + gap
                                                 : d;
        out.frequencyOffsets[(size_t) i] = off0[i] + wrapped * frac;
    }
}

inline void sampleLayeredFrame (const SpectralModel& src, const LayerMorphZ& layerZ,
                                const LayerGains& layerGains, SpectralModel& out) noexcept;

/** @brief El frame EFECTIVO (3 args, ganancias en reposo) — delega en el de 4. */
inline void sampleLayeredFrame (const SpectralModel& src, const LayerMorphZ& layerZ,
                                SpectralModel& out) noexcept
{
    sampleLayeredFrame (src, layerZ, restLayerGains(), out);
}

/** @brief Suma de capas con ganancia por capa (FASE 11.4). */
inline void sampleLayeredFrame (const SpectralModel& src, const LayerMorphZ& layerZ,
                                const LayerGains& layerGains, SpectralModel& out) noexcept
{
    if (src.layerCount <= 1)
    {
        sampleLayerFrame (src, 0, layerZ[0], out);
        return;
    }

    SpectralModel layerFrame;
    float layerF0[SpectralModel::kMaxLayers] {};
    float layerEnergy[SpectralModel::kMaxLayers] {};

    sampleLayerFrame (src, 0, layerZ[0], layerFrame);
    if (layerGains[0] != 1.0f)
        for (int i = 0; i < 64; ++i)
            layerFrame.amplitudes[(size_t) i] *= layerGains[0];
    out = layerFrame;
    layerF0[0] = layerFrame.frameF0;

    float best[64];
    for (int i = 0; i < 64; ++i)
    {
        best[i] = std::abs (out.amplitudes[(size_t) i]);
        layerEnergy[0] += best[i];
    }

    for (int l = 1; l < src.layerCount; ++l)
    {
        sampleLayerFrame (src, l, layerZ[(size_t) l], layerFrame);
        layerF0[(size_t) l] = layerFrame.frameF0;

        float energy = 0.0f;

        if (layerGains[(size_t) l] != 1.0f)
            for (int i = 0; i < 64; ++i)
                layerFrame.amplitudes[(size_t) i] *= layerGains[(size_t) l];

        for (int i = 0; i < 64; ++i)
        {
            const float amp = layerFrame.amplitudes[(size_t) i];
            const float mag = std::abs (amp);
            energy += mag;

            if (mag > best[i])
            {
                best[i] = mag;
                out.frequencyOffsets[(size_t) i] = layerFrame.frequencyOffsets[(size_t) i];
            }

            out.amplitudes[(size_t) i] += amp;
        }

        layerEnergy[(size_t) l] = energy;
    }

    int dominant = 0;
    for (int l = 1; l < src.layerCount; ++l)
        if (layerEnergy[(size_t) l] > layerEnergy[(size_t) dominant])
            dominant = l;

    out.frameF0 = layerF0[(size_t) dominant];
}

} // namespace NEURONiK::Common
