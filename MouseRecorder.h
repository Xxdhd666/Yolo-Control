#pragma once

#include <vector>

struct MouseFrame
{
    double timestamp;

    float x;
    float y;

    float dx;
    float dy;
};

class MouseRecorder
{
public:

    void StartRecording();

    void StopRecording();

    void AddFrame(
        double timestamp,
        float x,
        float y,
        float dx,
        float dy
    );

    bool IsRecording() const;

    const std::vector<MouseFrame>& GetFrames() const;

private:

    bool recording = false;

    std::vector<MouseFrame> frames;
};