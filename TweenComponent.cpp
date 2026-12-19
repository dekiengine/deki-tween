#include "TweenComponent.h"
#include "TweenManager.h"
#include <deki/Time.h>
#include <deki/Object.h>

#include <cmath>

namespace DekiTween
{

TweenComponent::TweenComponent()
    : targetType(TweenTargetType::Position),
      endValue(0.0f, 0.0f, 0.0f),
      duration(1.0f),
      delay(0.0f),
      easeType(DekiTween::EaseType::Linear),
      loops(0),
      pingPong(false),
      autoPlay(true),
      relative(false),
      m_Elapsed(0.0f),
      m_DelayElapsed(0.0f),
      m_CurrentLoop(0),
      m_Reversed(false),
      m_HasCompleted(false),
      m_IsPlaying(false),
      m_IsPaused(false),
      m_StartValue(0.0f, 0.0f, 0.0f)
{
}

TweenComponent::~TweenComponent()
{
}

void TweenComponent::Awake()
{
    // Nothing to cache: Play() captures the start value.
}

void TweenComponent::Start()
{
    if (autoPlay)
    {
        Play();
    }
}

void TweenComponent::Update()
{
    // Also update the global TweenManager, for tweens made through the static API.
    DekiTween::TweenManager::Instance().EnsureUpdatedThisFrame();

    if (!m_IsPlaying || m_IsPaused)
    {
        return;
    }

    // Deki::Time returns float milliseconds; convert to seconds.
    float deltaSeconds = Deki::Time::GetDeltaTimeF() / 1000.0f;

    if (m_DelayElapsed < delay)
    {
        m_DelayElapsed += deltaSeconds;
        if (m_DelayElapsed < delay)
        {
            return;
        }
        // Use the time left over after the delay.
        deltaSeconds = m_DelayElapsed - delay;
    }

    m_Elapsed += deltaSeconds;
    float progress = duration > 0.0f ? (m_Elapsed / duration) : 1.0f;
    if (progress >= 1.0f)
    {
        progress = 1.0f;
    }

    float t = m_Reversed ? (1.0f - progress) : progress;
    float easedT = GetEasedProgress(t);

    ApplyValue(easedT);

    if (onValue)
    {
        onValue(easedT);
    }
    if (onUpdate)
    {
        onUpdate(progress);
    }

    if (progress >= 1.0f)
    {
        HandleLoopOrComplete();
    }
}

void TweenComponent::Play()
{
    m_IsPlaying = true;
    m_IsPaused = false;
    m_HasCompleted = false;
    m_Elapsed = 0.0f;
    m_DelayElapsed = 0.0f;
    m_CurrentLoop = 0;
    m_Reversed = false;

    m_StartValue = GetCurrentValue();
}

void TweenComponent::Pause()
{
    if (m_IsPlaying)
    {
        m_IsPaused = true;
    }
}

void TweenComponent::Resume()
{
    if (m_IsPlaying && m_IsPaused)
    {
        m_IsPaused = false;
    }
}

void TweenComponent::Stop()
{
    m_IsPlaying = false;
    m_IsPaused = false;
    m_Elapsed = 0.0f;
    m_DelayElapsed = 0.0f;
    m_CurrentLoop = 0;
    m_Reversed = false;
}

void TweenComponent::SetOnComplete(std::function<void()> callback)
{
    onComplete = callback;
}

float TweenComponent::GetProgress() const
{
    if (duration <= 0.0f)
    {
        return 1.0f;
    }
    return m_Elapsed / duration;
}

Deki::Vector3 TweenComponent::GetCurrentValue() const
{
    Deki::Object* owner = GetOwner();
    if (!owner)
    {
        return Deki::Vector3(0.0f, 0.0f, 0.0f);
    }

    switch (targetType)
    {
        case TweenTargetType::Position: return Deki::Vector3(owner->GetX(), owner->GetY(), 0.0f);
        case TweenTargetType::Scale: return Deki::Vector3(owner->GetScaleX(), owner->GetScaleY(), 0.0f);
        case TweenTargetType::Rotation: return Deki::Vector3(0.0f, 0.0f, owner->GetLocalRotation());
        default: return Deki::Vector3(0.0f, 0.0f, 0.0f);
    }
}

void TweenComponent::ApplyValue(float easedT)
{
    Deki::Object* owner = GetOwner();
    if (!owner)
    {
        return;
    }

    // Relative adds endValue to the start; absolute uses it as is.
    Deki::Vector3 targetValue = relative ? m_StartValue + endValue : endValue;

    Deki::Vector3 value = Deki::Vector3::Lerp(m_StartValue, targetValue, easedT);

    switch (targetType)
    {
        case TweenTargetType::Position: owner->SetLocalPosition(value.x, value.y); break;
        case TweenTargetType::Scale: owner->SetScale(value.x, value.y); break;
        case TweenTargetType::Rotation: owner->SetRotation(value.z); break;
        case TweenTargetType::Count:
            // Not a real target type
            break;
    }
}

float TweenComponent::GetEasedProgress(float t) const
{
    DekiTween::EasingFunc func = DekiTween::Ease::GetFunction(easeType);
    return func(t);
}

void TweenComponent::HandleLoopOrComplete()
{
    if (loops == -1 || m_CurrentLoop < loops - 1)
    {
        m_CurrentLoop++;
        // The time past the end belongs to the next pass: dropped, each pass
        // would run up to a frame late, and tweens started at different
        // moments would drift apart
        m_Elapsed = duration > 0.0f ? std::fmod(m_Elapsed - duration, duration) : 0.0f;

        if (pingPong)
        {
            m_Reversed = !m_Reversed;
        }
    }
    else
    {
        m_IsPlaying = false;
        m_HasCompleted = true;

        if (onComplete)
        {
            onComplete();
        }
    }
}

}  // namespace DekiTween
