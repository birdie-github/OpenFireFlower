#include "app/playback.h"
#include "render/renderer.h"

#include <jni.h>
#include <stdexcept>

namespace {

struct Session {
    fireflower::Playback player{2027};
    std::vector<fireflower::render::Instance> lights;
    std::optional<Renderer> renderer;

    void discardContext()
    {
        if (renderer)
            renderer->contextLost();
        renderer.reset();
    }
};

Session& session(jlong handle)
{
    return *reinterpret_cast<Session*>(handle);
}

} // namespace

extern "C" {

JNIEXPORT jlong JNICALL
Java_io_github_birdie_openfireflower_MainActivity_create(JNIEnv* env, jclass)
{
    try {
        return reinterpret_cast<jlong>(new Session);
    } catch (const std::exception& e) {
        env->ThrowNew(env->FindClass("java/lang/IllegalStateException"), e.what());
        return 0;
    }
}

JNIEXPORT void JNICALL
Java_io_github_birdie_openfireflower_MainActivity_surface(JNIEnv* env, jclass, jlong handle)
{
    auto& state = session(handle);
    state.discardContext();
    try {
        state.renderer.emplace();
    } catch (const std::exception& e) {
        env->ThrowNew(env->FindClass("java/lang/IllegalStateException"), e.what());
    }
}

JNIEXPORT void JNICALL
Java_io_github_birdie_openfireflower_MainActivity_draw(
    JNIEnv* env, jclass, jlong handle, jint width, jint height, jdouble seconds,
    jint scene, jboolean replay, jboolean low, jboolean hold, jboolean ghosts)
{
    auto& state = session(handle);
    if (!state.renderer || width <= 0 || height <= 0)
        return;
    try {
        auto& player = state.player;
        if ((player.detail() == fireflower::Detail::low) != bool(low))
            player.toggle_low();
        if (replay || player.scene() != scene)
            player.restart(scene);
        player.hold = hold;
        player.advance(seconds);
        const auto view = player.frame(double(width)/height, state.lights);
        state.renderer->draw(view, state.lights, width, height, player.detail(), ghosts);
    } catch (const std::exception& e) {
        env->ThrowNew(env->FindClass("java/lang/IllegalStateException"), e.what());
    }
}

JNIEXPORT void JNICALL
Java_io_github_birdie_openfireflower_MainActivity_destroy(JNIEnv*, jclass, jlong handle)
{
    auto* state = reinterpret_cast<Session*>(handle);
    if (state) {
        state->discardContext();
        delete state;
    }
}

}
