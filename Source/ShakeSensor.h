#pragma once

#include <juce_osc/juce_osc.h>
#include <cmath>
#include <functional>

namespace BellRoom
{

/** Turns a phone's movement into strikes. Any app that sends its motion sensor over OSC works: a message with three
    numbers is an acceleration, and "/bell/3" with a number from 0 to 1 strikes the third bell. */
class ShakeSensor : private juce::OSCReceiver::Listener<juce::OSCReceiver::MessageLoopCallback>
{
public:
    ShakeSensor() { receiver.addListener(this); }
    ~ShakeSensor() override { receiver.removeListener(this); receiver.disconnect(); }

    /** bell -1 is the one that sounded last. Called on the message thread */
    std::function<void(int bell, float velocity)> onStrike;

    /** Listens for messages from the network on this port, or stops with 0. Returns false if the port is taken */
    bool listen(int newPort)
    {
        if (newPort == port)
            return true;
        receiver.disconnect();
        port = 0;
        if (newPort == 0)
            return true;
        if (!receiver.connect(newPort))
            return false;
        port = newPort;
        return true;
    }
    int getPort() const noexcept { return port; }

    /** One reading of the sensor, in g or in m/s2, at a time in seconds */
    void motion(float x, float y, float z, double now)
    {
        const float size = std::sqrt(x * x + y * y + z * z);
        if (!std::isfinite(size) || size > 1000.0f)
            return;
        // The slow part is gravity, which also tells the unit apart
        steady += 0.05f * (size - steady);
        const float scale = steady > 4.0f ? 1.0f / 9.81f : 1.0f;
        const float dx = (x - last[0]) * scale, dy = (y - last[1]) * scale, dz = (z - last[2]) * scale;
        last[0] = x; last[1] = y; last[2] = z;
        if (readings++ == 0)
            return;
        // A clapper hits when the hand changes direction
        const float jerk = std::sqrt(dx * dx + dy * dy + dz * dz);
        if (jerk > 0.55f && now - lastStrike > 0.085)
        {
            lastStrike = now;
            if (onStrike) onStrike(-1, juce::jlimit(0.2f, 1.0f, 0.2f + 0.32f * (jerk - 0.4f)));
        }
    }

private:
    void oscMessageReceived(const juce::OSCMessage& message) override { handle(message); }
    void oscBundleReceived(const juce::OSCBundle& bundle) override
    {
        for (const auto& element : bundle)
            if (element.isMessage())
                handle(element.getMessage());
    }

    void handle(const juce::OSCMessage& message)
    {
        float values[3] {};
        int count = 0;
        for (const auto& a : message)
            if (count < 3 && (a.isFloat32() || a.isInt32()))
                values[count++] = a.isFloat32() ? a.getFloat32() : static_cast<float>(a.getInt32());
        const auto address = message.getAddressPattern().toString();
        if (address.startsWith("/bell/"))
        {
            const int bell = address.substring(6).getIntValue();
            const float velocity = count > 0 ? values[0] : 0.8f;
            if (bell >= 1 && bell <= 16 && velocity > 0.0f && std::isfinite(velocity) && onStrike)
                onStrike(bell - 1, juce::jmin(1.0f, velocity));
        }
        else if (count == 3)
            motion(values[0], values[1], values[2], juce::Time::getMillisecondCounterHiRes() * 0.001);
    }

    juce::OSCReceiver receiver;
    int port = 0;
    float last[3] {}, steady = 1.0f;
    double lastStrike = -1.0;
    int readings = 0;
};

} // namespace BellRoom
