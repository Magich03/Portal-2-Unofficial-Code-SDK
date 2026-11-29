#include "tier1/strtools.h"

// These entry points deliberately have different native byte-ordering rules.
// Use explicit signedness so platform char defaults cannot change the result.
int _V_stricmp(const char *left, const char *right)
{
    for (;;)
    {
        int a = static_cast<unsigned char>(*left++);
        int b = static_cast<unsigned char>(*right++);
        if (a == b)
        {
            if (!a) return 0;
            continue;
        }
        if (!b) return a;
        if (a >= 'A' && a <= 'Z') a += 'a' - 'A';
        if (b >= 'A' && b <= 'Z') b += 'a' - 'A';
        if (a != b) return a - b;
    }
}

int V_strcasecmp(const char *left, const char *right)
{
    return _V_stricmp(left, right);
}

int V_strncasecmp(const char *left, const char *right, int count)
{
    while (count > 0)
    {
        --count;
        int a = static_cast<signed char>(*left++);
        int b = static_cast<signed char>(*right++);
        if (a != b)
        {
            if (a >= 'a' && a <= 'z') a -= 'a' - 'A';
            if (b >= 'a' && b <= 'z') b -= 'a' - 'A';
            if (a != b) return a < b ? -1 : 1;
        }
        if (!a) return 0;
    }
    return 0;
}

int V_strnicmp(const char *left, const char *right, int count)
{
    return V_strncasecmp(left, right, count);
}

int V_strncmp(const char *left, const char *right, int count)
{
    while (count > 0)
    {
        --count;
        const int a = static_cast<signed char>(*left++);
        const int b = static_cast<signed char>(*right++);
        if (a != b) return a < b ? -1 : 1;
        if (!a) return 0;
    }
    return 0;
}
