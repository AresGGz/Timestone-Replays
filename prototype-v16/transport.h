#ifndef REPLAY_TRANSPORT_H
#define REPLAY_TRANSPORT_H
/* Replay cursor is the next native frame to simulate, not a render counter.
 * Seek is bounded by the recorded input count; the last displayed state is
 * produced by the preceding tick. No native frame counter is set directly. */
static unsigned replay_extra(unsigned frame, unsigned total_frames, unsigned target, unsigned rate,
                             int taking_over)
{
    if (frame >= total_frames)
        return 0;
    unsigned remaining = total_frames - frame;
    if (target && target > frame && target - frame < remaining)
        remaining = target - frame;
    if (taking_over || rate < 2)
        return 0;
    unsigned extra = (rate > 8 ? 8 : rate) - 1;
    return extra < remaining - 1 ? extra : remaining - 1;
}
static unsigned replay_target(unsigned frame, unsigned total_frames, int delta)
{
    long long result = (long long)frame + delta;
    if (result < 0)
        return 0;
    if ((unsigned long long)result >= total_frames)
        return total_frames ? total_frames - 1 : 0;
    return (unsigned)result;
}
#endif
