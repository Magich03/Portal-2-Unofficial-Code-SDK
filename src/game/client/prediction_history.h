// Prediction history operations shared by the client and its regression tests.
#ifndef PREDICTION_HISTORY_H
#define PREDICTION_HISTORY_H

#include <stddef.h>
#include <string.h>

// Move retained history to the server tick timeline. Recycle the displaced
// buffers and extend the nearest endpoint into ticks without a saved sample.
// The caller supplies allocated, distinct buffers and 0 <= count <= Capacity.
template <size_t Capacity>
void ShiftPredictionHistoryTicks( unsigned char *(&history)[Capacity], int delta,
                                 int count, size_t bytes )
{
    if ( count == 0 || delta < -count )
        return;
    if ( delta > count )
        delta = count;

    unsigned char *saved[Capacity];
    memcpy( saved, history, count * sizeof( saved[0] ) );
    if ( delta < 0 )
    {
        const int retained = count + delta;
        for ( int i = 0; i < retained; ++i )
            history[i - delta] = saved[i];
        for ( int i = retained; i < count; ++i )
        {
            history[i - retained] = saved[i];
            memcpy( saved[i], saved[0], bytes );
        }
    }
    else
    {
        const int retained = count - delta;
        for ( int i = 0; i < retained; ++i )
            history[i] = saved[i + delta];
        for ( int i = retained; i < count; ++i )
        {
            history[i] = saved[i - retained];
            memcpy( history[i], saved[count - 1], bytes );
        }
    }
}

#endif
