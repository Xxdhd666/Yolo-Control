#include "MouseRecorder.h"

void MouseRecorder::StartRecording()
{
    frames.clear();

    recording = true;
}

void MouseRecorder::StopRecording()
{
    recording = false;
}

void MouseRecorder::AddFrame(
    double timestamp,
    float x,
    float y,
    float dx,
    float dy
)
{
    if (!recording)
        return;

    frames.push_back({
        timestamp,
        x,
        y,
        dx,
        dy
        });
}

bool MouseRecorder::IsRecording() const
{
    return recording;
}

const std::vector<MouseFrame>& MouseRecorder::GetFrames() const
{
    return frames;
}