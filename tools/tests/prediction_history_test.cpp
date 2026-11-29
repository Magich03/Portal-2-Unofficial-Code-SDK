#include "prediction_history.h"
#include <cstdio>
#include <cstdlib>
#include <climits>

static void Check( bool condition, int count, int delta, const char *what )
{
    if ( !condition ) { fprintf( stderr, "%s count=%d delta=%d\n", what, count, delta ); exit(2); }
}
int main()
{
    const int capacity = 150;
    unsigned cases = 0;
    for ( int count = 0; count <= capacity; ++count )
    for ( int scenario = -152; scenario <= 154; ++scenario )
    {
        const int delta = scenario == 153 ? INT_MIN : scenario == 154 ? INT_MAX : scenario;
        unsigned char storage[capacity][39];
        unsigned char *history[capacity];
        for ( int i = 0; i < capacity; ++i )
        {
            memset( storage[i], i, sizeof(storage[i]) );
            history[i] = storage[i] + 1;
        }
        ShiftPredictionHistoryTicks( history, delta, count, 37 );
        bool seen[capacity] = {};
        for ( int i = 0; i < capacity; ++i )
        {
            int owner = -1;
            for ( int j = 0; j < capacity; ++j )
                if ( history[i] == storage[j] + 1 ) owner = j;
            Check( owner >= 0 && !seen[owner], count, delta, "buffer ownership" );
            seen[owner] = true;
            int sample = i;
            if ( i < count && delta >= -count )
            {
                // The server timeline selects a clamped sample from the old history.
                const long long shifted = static_cast<long long>(i) + delta;
                sample = shifted < 0 ? 0 : shifted >= count ? count - 1 : static_cast<int>(shifted);
            }
            for ( int b = 0; b < 37; ++b )
                Check( history[i][b] == sample, count, delta, "history sample" );
            Check( storage[i][0] == i && storage[i][38] == i, count, delta, "buffer guard" );
            if ( i >= count ) Check( history[i] == storage[i] + 1, count, delta, "inactive history" );
        }
        ++cases;
    }
    printf( "%u prediction history cases passed\n", cases );
}
