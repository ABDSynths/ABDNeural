#include "Source/Main/ABDNeuronikPluginAdapter.h"
#include "Testing/RtAllocationGuard.h"

ABD_INSTALL_GLOBAL_RT_NEW_HOOKS()

#include <array>
#include <cmath>
#include <cstdio>
#include <string>

namespace
{
int gPassed = 0;
int gFailed = 0;

void check(bool cond, const char* msg)
{
    if (cond) { ++gPassed; std::printf("  [PASS] %s\n", msg); }
    else { ++gFailed; std::printf("  [FAIL] %s\n", msg); }
}
} // namespace

int main()
{
    std::printf("=== NEURONiK PluginAdapter & DAW Roundtrip Tests ===\n");

    auto engine = abd::plugin::createPluginEngine();
    check(engine != nullptr, "createPluginEngine returns non-null");
    if (!engine) return 1;

    engine->prepare(48000.0, 128);
    check(engine->getParamCount() > 0, "exposes parameters from ParameterRegistry.gen.h");
    check(engine->getLatencySamples() == 0u, "getLatencySamples is 0");

    engine->setParamByIndex(0, 80.0f);
    const std::string savedJson = engine->serializeStateJson();
    check(!savedJson.empty(), "serializeStateJson produces non-empty JSON");

    engine->setParamByIndex(0, 10.0f);
    check(engine->deserializeStateJson(savedJson), "deserializeStateJson succeeds");

    check(engine->handleCustomBridgeCall("getStateJson", "{}").find("\"ok\"") != std::string::npos, "RPC getStateJson works");
    check(engine->handleCustomBridgeCall("getTelemetryJson", "{}").find("\"ok\"") != std::string::npos, "RPC getTelemetryJson works");
    check(engine->handleCustomBridgeCall("getBankStatus", "{}").find("\"ok\"") != std::string::npos, "RPC getBankStatus works");
    const std::string unknown = engine->handleCustomBridgeCall("unknown_method", "{}");
    check(unknown.find("\"error\":\"unknown_method\"") != std::string::npos, "RPC unknown_method returns {ok:false,error:\"unknown_method\"}");

    float regVal = 0.0f;
    check(engine->setParamByKey("test", 0.5f) || engine->getParamByIndex(0, regVal), "setParamByKey/getParamByIndex available");

    std::array<float, 128> outL {}, outR {};
    engine->renderBlock(outL.data(), outR.data(), 128);
    bool allFinite = true;
    bool nonSilent = false;
    for (int i = 0; i < 128; ++i) {
        if (!std::isfinite(outL[i]) || !std::isfinite(outR[i])) allFinite = false;
        if (std::fabs(outL[i]) > 0.001f || std::fabs(outR[i]) > 0.001f) nonSilent = true;
    }
    check(allFinite, "renderBlock produces finite audio");
    check(nonSilent, "renderBlock produces non-silent audio");

    outL.fill(0.5f);
    outR.fill(-0.5f);
    engine->processBlockBypassed(outL.data(), outR.data(), 128);
    float maxBypass = 0.0f;
    for (int i = 0; i < 128; ++i) maxBypass = std::max(maxBypass, std::fabs(outL[i]));
    check(maxBypass == 0.0f, "processBlockBypassed clears output buffers");

    {
        abd::testing::RtAllocationGuard rtGuard;
        engine->renderBlock(outL.data(), outR.data(), 128);
        check(rtGuard.isZeroAlloc(), "0 heap allocations on RT renderBlock");
    }

    check(engine->handleCustomBridgeCall("noteOn", "{\"note\":60,\"velocity\":0.9}").find("\"ok\"") != std::string::npos, "RPC noteOn accepted");
    engine->renderBlock(outL.data(), outR.data(), 128);
    check(engine->handleCustomBridgeCall("noteOff", "{\"note\":60}").find("\"ok\"") != std::string::npos, "RPC noteOff accepted");
    check(engine->handleCustomBridgeCall("allNotesOff", "{}").find("\"ok\"") != std::string::npos, "RPC allNotesOff accepted");

    std::printf("Passed: %d, Failed: %d\n", gPassed, gFailed);
    return (gFailed == 0) ? 0 : 1;
}
